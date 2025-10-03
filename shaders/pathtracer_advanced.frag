#version 450 core

out vec4 FragColor;

in vec2 v_texCoord;

// Camera uniforms
uniform vec3 u_cameraPos;
uniform mat4 u_cameraToWorld;
uniform mat4 u_invProjection;
uniform float u_fov;
uniform float u_near;
uniform float u_far;

// Rendering parameters
uniform int u_samplesPerPixel;
uniform int u_maxBounces;
uniform int u_frameIndex;
uniform vec2 u_resolution;
uniform float u_time;
uniform int u_randomSeed;

// Material structure
struct Material {
    vec3 albedo;
    float metallic;
    float roughness;
    float ior;
    vec3 emission;
    int type;  // 0=Lambertian, 1=GGX, 2=Glass, 4=Emissive
};

// Primitive structures
struct Sphere {
    vec3 center;
    float radius;
    Material mat;
};

struct Plane {
    vec3 point;
    vec3 normal;
    Material mat;
};

struct Cube {
    vec3 center;
    vec3 size;
    Material mat;
};

// Scene data
uniform int u_numSpheres;
uniform int u_numPlanes;
uniform int u_numCubes;

uniform Sphere u_spheres[64];
uniform Plane u_planes[64];
uniform Cube u_cubes[64];

// Lighting
uniform int u_numAreaLights;
uniform int u_useHDRI;
uniform sampler2D u_hdriTexture;
uniform float u_hdriIntensity;
uniform vec3 u_ambientColor;
uniform float u_ambientIntensity;

// Random number generation (PCG)
uint g_rngState;

void initRNG(uvec2 pixelCoord, int frameIndex) {
    g_rngState = pixelCoord.x + pixelCoord.y * 1920u + uint(frameIndex) * 719393u;
}

uint pcg_hash() {
    g_rngState = g_rngState * 747796405u + 2891336453u;
    uint state = g_rngState;
    uint word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

float randomFloat() {
    return float(pcg_hash()) / 4294967296.0;
}

vec3 randomInUnitSphere() {
    float theta = randomFloat() * 6.28318530718;
    float phi = acos(2.0 * randomFloat() - 1.0);
    float r = pow(randomFloat(), 0.333333);
    
    return vec3(
        r * sin(phi) * cos(theta),
        r * sin(phi) * sin(theta),
        r * cos(phi)
    );
}

vec3 randomCosineDirection(vec3 normal) {
    vec3 tangent = abs(normal.z) < 0.999 ? vec3(0, 0, 1) : vec3(1, 0, 0);
    tangent = normalize(cross(normal, tangent));
    vec3 bitangent = cross(normal, tangent);
    
    float r1 = randomFloat();
    float r2 = randomFloat();
    float phi = 2.0 * 3.14159265359 * r1;
    float cosTheta = sqrt(1.0 - r2);
    float sinTheta = sqrt(r2);
    
    return normalize(
        tangent * cos(phi) * sinTheta +
        bitangent * sin(phi) * sinTheta +
        normal * cosTheta
    );
}

// Ray structure
struct Ray {
    vec3 origin;
    vec3 direction;
};

struct HitRecord {
    bool hit;
    float t;
    vec3 point;
    vec3 normal;
    Material mat;
};

// Ray-sphere intersection
bool intersectSphere(Ray ray, Sphere sphere, float tMin, float tMax, out HitRecord rec) {
    vec3 oc = ray.origin - sphere.center;
    float a = dot(ray.direction, ray.direction);
    float half_b = dot(oc, ray.direction);
    float c = dot(oc, oc) - sphere.radius * sphere.radius;
    float discriminant = half_b * half_b - a * c;
    
    if (discriminant < 0.0) return false;
    
    float sqrtd = sqrt(discriminant);
    float root = (-half_b - sqrtd) / a;
    
    if (root < tMin || root > tMax) {
        root = (-half_b + sqrtd) / a;
        if (root < tMin || root > tMax) return false;
    }
    
    rec.hit = true;
    rec.t = root;
    rec.point = ray.origin + ray.direction * root;
    rec.normal = normalize(rec.point - sphere.center);
    rec.mat = sphere.mat;
    return true;
}

// Ray-plane intersection
bool intersectPlane(Ray ray, Plane plane, float tMin, float tMax, out HitRecord rec) {
    float denom = dot(plane.normal, ray.direction);
    if (abs(denom) < 0.0001) return false;
    
    float t = dot(plane.point - ray.origin, plane.normal) / denom;
    if (t < tMin || t > tMax) return false;
    
    rec.hit = true;
    rec.t = t;
    rec.point = ray.origin + ray.direction * t;
    rec.normal = plane.normal;
    rec.mat = plane.mat;
    return true;
}

// Ray-cube intersection (AABB)
bool intersectCube(Ray ray, Cube cube, float tMin, float tMax, out HitRecord rec) {
    vec3 invDir = 1.0 / ray.direction;
    vec3 t0 = (cube.center - cube.size * 0.5 - ray.origin) * invDir;
    vec3 t1 = (cube.center + cube.size * 0.5 - ray.origin) * invDir;
    
    vec3 tmin = min(t0, t1);
    vec3 tmax = max(t0, t1);
    
    float tNear = max(max(tmin.x, tmin.y), tmin.z);
    float tFar = min(min(tmax.x, tmax.y), tmax.z);
    
    if (tNear > tFar || tFar < tMin || tNear > tMax) return false;
    
    float t = tNear > tMin ? tNear : tFar;
    
    rec.hit = true;
    rec.t = t;
    rec.point = ray.origin + ray.direction * t;
    
    // Determine normal
    vec3 c = rec.point - cube.center;
    vec3 absC = abs(c);
    if (absC.x > absC.y && absC.x > absC.z) {
        rec.normal = vec3(sign(c.x), 0, 0);
    } else if (absC.y > absC.z) {
        rec.normal = vec3(0, sign(c.y), 0);
    } else {
        rec.normal = vec3(0, 0, sign(c.z));
    }
    
    rec.mat = cube.mat;
    return true;
}

// Scene intersection
bool intersectScene(Ray ray, float tMin, float tMax, out HitRecord rec) {
    rec.hit = false;
    float closest = tMax;
    HitRecord tempRec;
    
    // Check spheres
    for (int i = 0; i < u_numSpheres; i++) {
        if (intersectSphere(ray, u_spheres[i], tMin, closest, tempRec)) {
            closest = tempRec.t;
            rec = tempRec;
        }
    }
    
    // Check planes
    for (int i = 0; i < u_numPlanes; i++) {
        if (intersectPlane(ray, u_planes[i], tMin, closest, tempRec)) {
            closest = tempRec.t;
            rec = tempRec;
        }
    }
    
    // Check cubes
    for (int i = 0; i < u_numCubes; i++) {
        if (intersectCube(ray, u_cubes[i], tMin, closest, tempRec)) {
            closest = tempRec.t;
            rec = tempRec;
        }
    }
    
    return rec.hit;
}

// Fresnel-Schlick approximation
vec3 fresnelSchlick(float cosTheta, vec3 F0) {
    return F0 + (1.0 - F0) * pow(1.0 - cosTheta, 5.0);
}

// GGX Distribution
float distributionGGX(vec3 N, vec3 H, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;
    
    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = 3.14159265359 * denom * denom;
    
    return a2 / max(denom, 0.0001);
}

// Environment sampling (HDRI or sky)
vec3 sampleEnvironment(vec3 direction) {
    if (u_useHDRI == 1) {
        float phi = atan(direction.z, direction.x);
        float theta = acos(direction.y);
        vec2 uv = vec2(phi / (2.0 * 3.14159265359) + 0.5, theta / 3.14159265359);
        return texture(u_hdriTexture, uv).rgb * u_hdriIntensity;
    } else {
        float t = direction.y * 0.5 + 0.5;
        
        // ✅ УМЕНЬШИТЬ яркость неба
        vec3 skyTop = vec3(0.5, 0.7, 1.0) * 0.5;      // БЫЛО * 2.0
        vec3 skyHorizon = vec3(0.8, 0.9, 1.0) * 0.8;  // БЫЛО * 3.0
        vec3 skyColor = mix(skyHorizon, skyTop, t);
        
        return skyColor * u_ambientIntensity;
    }
}
// Path tracing main loop
vec3 trace(Ray ray) {
    vec3 radiance = vec3(0.0);
    vec3 throughput = vec3(1.0);
    
    for (int bounce = 0; bounce < u_maxBounces; bounce++) {
        HitRecord rec;
        
        if (!intersectScene(ray, 0.001, 10000.0, rec)) {
            // Hit environment
            radiance += throughput * sampleEnvironment(ray.direction);
            break;
        }
        
        // Add emission
        radiance += throughput * rec.mat.emission;
        
        // Russian roulette (after bounce 3)
        if (bounce > 3) {
            float p = max(throughput.r, max(throughput.g, throughput.b));
            if (randomFloat() > p) break;
            throughput /= p;
        }
        
        // Material scattering
        vec3 newDirection;
        vec3 attenuation;
        
        if (rec.mat.type == 0) {
            // Lambertian diffuse
            newDirection = randomCosineDirection(rec.normal);
            attenuation = rec.mat.albedo;
        }
        else if (rec.mat.type == 1) {
            // GGX specular (simplified)
            vec3 reflected = reflect(ray.direction, rec.normal);
            newDirection = normalize(reflected + rec.mat.roughness * randomInUnitSphere());
            
            vec3 F0 = mix(vec3(0.04), rec.mat.albedo, rec.mat.metallic);
            float cosTheta = max(dot(-ray.direction, rec.normal), 0.0);
            vec3 F = fresnelSchlick(cosTheta, F0);
            
            attenuation = mix(rec.mat.albedo, F, rec.mat.metallic);
        }
        else if (rec.mat.type == 2) {
            // Glass (refraction)
            bool fromOutside = dot(ray.direction, rec.normal) < 0.0;
            vec3 normal = fromOutside ? rec.normal : -rec.normal;
            float eta = fromOutside ? (1.0 / rec.mat.ior) : rec.mat.ior;
            
            vec3 refracted = refract(ray.direction, normal, eta);
            if (length(refracted) < 0.1 || randomFloat() < 0.2) {
                newDirection = reflect(ray.direction, normal);
            } else {
                newDirection = refracted;
            }
            
            attenuation = rec.mat.albedo;
        }
        else {
            // Emissive - terminate
            break;
        }
        
        throughput *= attenuation;
        ray.origin = rec.point + rec.normal * 0.001;
        ray.direction = normalize(newDirection);
    }
    
    return radiance;
}

void main() {
    initRNG(uvec2(gl_FragCoord.xy), u_frameIndex + u_randomSeed);
    
    vec3 color = vec3(0.0);
    int hitCount = 0;

    vec2 uv = gl_FragCoord.xy / u_resolution;
    
    bool has_geometry = (u_numSpheres + u_numPlanes + u_numCubes) > 0;
    
    if (!has_geometry) {
        vec3 debug_color = vec3(uv.x, uv.y, 0.5);
        FragColor = vec4(debug_color, 1.0);
        return;
    }
    
    // Multiple samples per pixel
    for (int s = 0; s < u_samplesPerPixel; s++) {
        // Jittered sample position
        vec2 jitter = vec2(randomFloat(), randomFloat()) - 0.5;
        vec2 uv = (gl_FragCoord.xy + jitter) / u_resolution;
        uv = uv * 2.0 - 1.0;  // [-1, 1]
        
        // Generate camera ray
        vec4 target = u_invProjection * vec4(uv, 1.0, 1.0);
        vec3 rayDir = normalize((u_cameraToWorld * vec4(normalize(target.xyz), 0.0)).xyz);
        
        Ray ray;
        ray.origin = u_cameraPos;
        ray.direction = rayDir;
        
        vec3 sample_color = trace(ray);
        
        if (length(sample_color) > 0.01) {
            hitCount++;
        }
        
        color += sample_color;
    }
    
    color /= float(u_samplesPerPixel);
    
    if (hitCount == 0 && length(color) < 0.001) {
        // Луч никогда ничего не пересек - показываем environment
        vec2 center_uv = vec2(0.5, 0.5);
        vec3 rayDir = normalize((u_cameraToWorld * vec4(normalize((u_invProjection * vec4(center_uv * 2.0 - 1.0, 1.0, 1.0)).xyz), 0.0)).xyz);
        vec3 env_color = sampleEnvironment(rayDir);
        FragColor = vec4(env_color * 0.3, 1.0);  // Затемненный environment
        return;
    }
    
    // Проверка на валидность
    if (any(isnan(color)) || any(isinf(color))) {
        color = vec3(1.0, 0.0, 1.0);  // Magenta
    }
    
    // Clamp
    color = clamp(color, 0.0, 100.0);
    
    FragColor = vec4(color, 1.0);
}