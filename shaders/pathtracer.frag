#version 330 core

in vec2 TexCoord;
out vec4 FragColor;

uniform vec3 u_cameraPos;
uniform vec3 u_cameraDir;
uniform vec3 u_cameraUp;
uniform vec3 u_cameraRight;
uniform float u_fov;
uniform vec2 u_resolution;

uniform int u_maxBounces;
uniform int u_samplesPerPixel;
uniform float u_time;
uniform int u_frameIndex;

#define MAX_PRIMITIVES 64
#define PI 3.14159265359
#define EPSILON 0.001
#define INV_PI 0.31830988618
#define MAX_RADIANCE 100.0

struct Sphere {
    vec3 center;
    float radius;
    vec3 color;
    int materialType;
    float roughness;
    float ior;
    float metalness;
    vec3 emission;
};

struct Plane {
    vec3 point;
    vec3 normal;
    vec3 color;
    int materialType;
    float roughness;
    float metalness;
    vec3 emission;
};

struct Cube {
    vec3 center;
    vec3 size;
    vec3 color;
    int materialType;
    float roughness;
    float ior;
    float metalness;
    vec3 emission;
};

uniform Sphere u_spheres[MAX_PRIMITIVES];
uniform Plane u_planes[MAX_PRIMITIVES];
uniform Cube u_cubes[MAX_PRIMITIVES];

uniform int u_numSpheres;
uniform int u_numPlanes;
uniform int u_numCubes;

struct Ray {
    vec3 origin;
    vec3 direction;
};

struct HitInfo {
    bool hit;
    float t;
    vec3 point;
    vec3 normal;
    vec3 color;
    int materialType;
    float roughness;
    float ior;
    float metalness;
    vec3 emission;
};

uint g_seed;

uint wang_hash(inout uint seed) {
    seed = uint(seed ^ uint(61)) ^ uint(seed >> uint(16));
    seed *= uint(9);
    seed = seed ^ (seed >> 4);
    seed *= uint(0x27d4eb2d);
    seed = seed ^ (seed >> 15);
    return seed;
}

float random() {
    g_seed = wang_hash(g_seed);
    return float(g_seed) / 4294967295.0;
}

vec2 random2() {
    return vec2(random(), random());
}

vec3 cosineSampleHemisphere(vec2 u) {
    float r = sqrt(u.x);
    float theta = 2.0 * PI * u.y;
    float x = r * cos(theta);
    float y = r * sin(theta);
    return vec3(x, y, sqrt(max(0.0, 1.0 - u.x)));
}

vec3 importanceSampleGGX(vec2 u, float roughness) {
    float a = roughness * roughness;
    float phi = 2.0 * PI * u.x;
    float cosTheta = sqrt((1.0 - u.y) / (1.0 + (a * a - 1.0) * u.y));
    float sinTheta = sqrt(1.0 - cosTheta * cosTheta);
    
    return vec3(
        sinTheta * cos(phi),
        sinTheta * sin(phi),
        cosTheta
    );
}

void buildONB(vec3 n, out vec3 tangent, out vec3 bitangent) {
    vec3 up = abs(n.z) < 0.999 ? vec3(0, 0, 1) : vec3(1, 0, 0);
    tangent = normalize(cross(up, n));
    bitangent = cross(n, tangent);
}

float D_GGX(float NoH, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    float NoH2 = NoH * NoH;
    float denom = NoH2 * (a2 - 1.0) + 1.0;
    denom = PI * denom * denom;
    return a2 / max(denom, 0.0001);
}

vec3 F_Schlick(float VoH, vec3 F0) {
    return F0 + (1.0 - F0) * pow(clamp(1.0 - VoH, 0.0, 1.0), 5.0);
}

float G_SmithGGX(float NoV, float NoL, float roughness) {
    float a = roughness * roughness;
    float k = (a + 1.0) * (a + 1.0) / 8.0;
    
    float G1V = NoV / (NoV * (1.0 - k) + k + 0.0001);
    float G1L = NoL / (NoL * (1.0 - k) + k + 0.0001);
    
    return G1V * G1L;
}

bool intersectSphere(Ray ray, Sphere sphere, out float t) {
    vec3 oc = ray.origin - sphere.center;
    float a = dot(ray.direction, ray.direction);
    float b = 2.0 * dot(oc, ray.direction);
    float c = dot(oc, oc) - sphere.radius * sphere.radius;
    float discriminant = b * b - 4.0 * a * c;
    
    if (discriminant < 0.0) return false;
    
    float sqrtD = sqrt(discriminant);
    float t1 = (-b - sqrtD) / (2.0 * a);
    float t2 = (-b + sqrtD) / (2.0 * a);
    
    if (t1 > EPSILON) {
        t = t1;
        return true;
    }
    if (t2 > EPSILON) {
        t = t2;
        return true;
    }
    return false;
}

bool intersectPlane(Ray ray, Plane plane, out float t) {
    float denom = dot(plane.normal, ray.direction);
    if (abs(denom) < EPSILON) return false;
    t = dot(plane.point - ray.origin, plane.normal) / denom;
    return t > EPSILON;
}

bool intersectCube(Ray ray, Cube cube, out float t, out vec3 normal) {
    vec3 halfSize = cube.size * 0.5;
    vec3 boxMin = cube.center - halfSize;
    vec3 boxMax = cube.center + halfSize;
    vec3 invDir = 1.0 / (ray.direction + vec3(0.0001));
    vec3 t1 = (boxMin - ray.origin) * invDir;
    vec3 t2 = (boxMax - ray.origin) * invDir;
    vec3 tmin = min(t1, t2);
    vec3 tmax = max(t1, t2);
    float tNear = max(max(tmin.x, tmin.y), tmin.z);
    float tFar = min(min(tmax.x, tmax.y), tmax.z);
    
    if (tNear > tFar || tFar < 0.0) return false;
    t = tNear > EPSILON ? tNear : tFar;
    
    vec3 hitPoint = ray.origin + ray.direction * t;
    vec3 d = hitPoint - cube.center;
    vec3 absD = abs(d / halfSize);
    
    if (absD.x > absD.y && absD.x > absD.z) {
        normal = vec3(sign(d.x), 0.0, 0.0);
    } else if (absD.y > absD.x && absD.y > absD.z) {
        normal = vec3(0.0, sign(d.y), 0.0);
    } else {
        normal = vec3(0.0, 0.0, sign(d.z));
    }
    return true;
}

HitInfo intersectScene(Ray ray) {
    HitInfo closestHit;
    closestHit.hit = false;
    closestHit.t = 1e30;
    
    for (int i = 0; i < u_numSpheres; i++) {
        float t;
        if (intersectSphere(ray, u_spheres[i], t) && t < closestHit.t) {
            closestHit.hit = true;
            closestHit.t = t;
            closestHit.point = ray.origin + t * ray.direction;
            closestHit.normal = normalize(closestHit.point - u_spheres[i].center);
            closestHit.color = u_spheres[i].color;
            closestHit.materialType = u_spheres[i].materialType;
            closestHit.roughness = u_spheres[i].roughness;
            closestHit.ior = u_spheres[i].ior;
            closestHit.metalness = u_spheres[i].metalness;
            closestHit.emission = u_spheres[i].emission;
        }
    }
    
    for (int i = 0; i < u_numPlanes; i++) {
        float t;
        if (intersectPlane(ray, u_planes[i], t) && t < closestHit.t) {
            closestHit.hit = true;
            closestHit.t = t;
            closestHit.point = ray.origin + t * ray.direction;
            closestHit.normal = u_planes[i].normal;
            closestHit.color = u_planes[i].color;
            closestHit.materialType = u_planes[i].materialType;
            closestHit.roughness = u_planes[i].roughness;
            closestHit.ior = 1.0;
            closestHit.metalness = u_planes[i].metalness;
            closestHit.emission = u_planes[i].emission;
        }
    }
    
    for (int i = 0; i < u_numCubes; i++) {
        float t;
        vec3 normal;
        if (intersectCube(ray, u_cubes[i], t, normal) && t < closestHit.t) {
            closestHit.hit = true;
            closestHit.t = t;
            closestHit.point = ray.origin + t * ray.direction;
            closestHit.normal = normal;
            closestHit.color = u_cubes[i].color;
            closestHit.materialType = u_cubes[i].materialType;
            closestHit.roughness = u_cubes[i].roughness;
            closestHit.ior = u_cubes[i].ior;
            closestHit.metalness = u_cubes[i].metalness;
            closestHit.emission = u_cubes[i].emission;
        }
    }
    
    return closestHit;
}

vec3 getSkyColor(vec3 direction) {
    float t = 0.5 * (direction.y + 1.0);
    return mix(vec3(1.0), vec3(0.5, 0.7, 1.0), t) * 1.2;
}

bool isValidFloat(float x) {
    return (x == x) && (abs(x) < 1e10);
}

bool isValidVec3(vec3 v) {
    return isValidFloat(v.x) && isValidFloat(v.y) && isValidFloat(v.z) 
           && all(greaterThanEqual(v, vec3(0.0)));
}

vec3 safeNormalize(vec3 v) {
    float len = length(v);
    return len > 0.0001 ? v / len : vec3(0.0, 1.0, 0.0);
}

vec3 pathTrace(Ray ray) {
    vec3 radiance = vec3(0.0);
    vec3 throughput = vec3(1.0);
    
    for (int bounce = 0; bounce < u_maxBounces; bounce++) {
        HitInfo hit = intersectScene(ray);
        
        if (!hit.hit) {
            radiance += throughput * getSkyColor(ray.direction);
            break;
        }
        
        vec3 emission = clamp(hit.emission, vec3(0.0), vec3(MAX_RADIANCE));
        radiance += throughput * emission;
        
        radiance = clamp(radiance, vec3(0.0), vec3(MAX_RADIANCE));
        
        if (bounce > 2) {
            float p = max(throughput.x, max(throughput.y, throughput.z));
            p = clamp(p, 0.05, 0.95);
            if (random() > p) break;
            throughput /= p;
        }
        
        vec3 N = safeNormalize(hit.normal);
        vec3 V = safeNormalize(-ray.direction);
        
        vec3 T, B;
        buildONB(N, T, B);
        
        if (hit.materialType == 0) {
            vec2 u = random2();
            vec3 localDir = cosineSampleHemisphere(u);
            vec3 L = safeNormalize(T * localDir.x + B * localDir.y + N * localDir.z);
            
            throughput *= hit.color;
            throughput = clamp(throughput, vec3(0.0), vec3(1.0));
            
            ray = Ray(hit.point + N * EPSILON, L);
        }
        else if (hit.materialType == 1) {
            vec2 u = random2();
            vec3 localH = importanceSampleGGX(u, hit.roughness);
            vec3 H = safeNormalize(T * localH.x + B * localH.y + N * localH.z);
            vec3 L = reflect(-V, H);
            
            if (dot(N, L) <= 0.0) break;
            
            float NoL = clamp(dot(N, L), 0.001, 1.0);
            float NoV = clamp(dot(N, V), 0.001, 1.0);
            float NoH = clamp(dot(N, H), 0.0, 1.0);
            float VoH = clamp(dot(V, H), 0.0, 1.0);
            
            vec3 F0 = mix(vec3(0.04), hit.color, hit.metalness);
            vec3 F = F_Schlick(VoH, F0);
            float G = G_SmithGGX(NoV, NoL, hit.roughness);
            
            throughput *= F * G * VoH / (NoH * NoV + 0.0001);
            throughput = clamp(throughput, vec3(0.0), vec3(1.0));
            
            ray = Ray(hit.point + N * EPSILON, L);
        }
        else if (hit.materialType == 2) {
            bool entering = dot(ray.direction, N) < 0.0;
            vec3 normal = entering ? N : -N;
            float eta = entering ? (1.0 / hit.ior) : hit.ior;
            
            vec3 refracted = refract(ray.direction, normal, eta);
            
            float cosTheta = abs(dot(ray.direction, normal));
            float r0 = (1.0 - hit.ior) / (1.0 + hit.ior);
            r0 = r0 * r0;
            float reflectance = r0 + (1.0 - r0) * pow(1.0 - cosTheta, 5.0);
            
            if (length(refracted) == 0.0 || random() < reflectance) {
                ray = Ray(hit.point + normal * EPSILON, reflect(ray.direction, normal));
            } else {
                ray = Ray(hit.point - normal * EPSILON, refracted);
            }
            
            throughput *= hit.color;
            throughput = clamp(throughput, vec3(0.0), vec3(1.0));
        }
        
        if (!isValidVec3(throughput) || !isValidVec3(radiance)) {
            return vec3(0.0);
        }
    }
    
    return clamp(radiance, vec3(0.0), vec3(MAX_RADIANCE));
}

void main() {
    // ИСПРАВЛЕНИЕ: Правильное вычисление UV с учетом aspect ratio
    vec2 uv = (gl_FragCoord.xy / u_resolution) * 2.0 - 1.0;
    uv.x *= u_resolution.x / u_resolution.y;  // ← ЭТО КЛЮЧЕВОЕ
    
    g_seed = uint(gl_FragCoord.x) * uint(1973) + 
             uint(gl_FragCoord.y) * uint(9277) + 
             uint(u_frameIndex) * uint(26699);
    g_seed = wang_hash(g_seed);
    
    vec3 totalRadiance = vec3(0.0);
    
    for (int s = 0; s < u_samplesPerPixel; s++) {
        float stratumX = (float(s % 2) + random()) / 2.0;
        float stratumY = (float(s / 2) + random()) / 2.0;
        vec2 jitter = (vec2(stratumX, stratumY) - 0.5) / u_resolution;
        vec2 pixelUV = uv + jitter;
        
        // ИСПРАВЛЕНИЕ: Правильное вычисление направления луча
        float tanHalfFov = tan(radians(u_fov * 0.5));
        vec3 rayDir = normalize(
            pixelUV.x * tanHalfFov * u_cameraRight +
            pixelUV.y * tanHalfFov * u_cameraUp +
            u_cameraDir
        );
        
        Ray ray = Ray(u_cameraPos, rayDir);
        vec3 sampleRadiance = pathTrace(ray);
        
        if (isValidVec3(sampleRadiance)) {
            totalRadiance += sampleRadiance;
        }
    }
    
    FragColor = vec4(totalRadiance, 1.0);
}
