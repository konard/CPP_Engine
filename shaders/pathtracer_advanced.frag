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
uniform int u_frameIndex;
uniform float u_time;


#define MAX_PRIMITIVES 64
#define MAX_LIGHTS 16

struct Sphere {
    vec3 center;
    float radius;
    vec3 albedo;
    float metallic;
    float roughness;
    float ior;
    int materialType;  // 0=Diffuse, 1=Metal, 2=Glass
    vec3 emission;
    float emissionStrength;
};

struct Plane {
    vec3 point;
    vec3 normal;
    vec3 albedo;
    float metallic;
    float roughness;
    int materialType;
    vec3 emission;
    float emissionStrength;
};

struct Cube {
    vec3 center;
    vec3 size;
    vec3 albedo;
    float metallic;
    float roughness;
    float ior;
    int materialType;
    vec3 emission;
    float emissionStrength;
};

struct AreaLight {
    vec3 position;
    vec3 u;  // Width vector
    vec3 v;  // Height vector
    vec3 emission;
    float intensity;
};

uniform Sphere u_spheres[MAX_PRIMITIVES];
uniform Plane u_planes[MAX_PRIMITIVES];
uniform Cube u_cubes[MAX_PRIMITIVES];
uniform AreaLight u_areaLights[MAX_LIGHTS];

uniform int u_numSpheres;
uniform int u_numPlanes;
uniform int u_numCubes;
uniform int u_numAreaLights;

#define PI 3.14159265359
#define TWO_PI 6.28318530718
#define INV_PI 0.31830988618
#define EPSILON 0.001
#define MAX_FLOAT 1e30
#define MIN_ROUGHNESS 0.045  // Minimum roughness to avoid singularities

uint g_seed;

uint pcg_hash(inout uint seed) {
    uint state = seed * 747796405u + 2891336453u;
    uint word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    seed = (word >> 22u) ^ word;
    return seed;
}

float random() {
    g_seed = pcg_hash(g_seed);
    return float(g_seed) * (1.0 / 4294967296.0);
}

vec2 random2() {
    return vec2(random(), random());
}

vec3 random3() {
    return vec3(random(), random(), random());
}

float luminance(vec3 color) {
    return dot(color, vec3(0.2126, 0.7152, 0.0722));
}

vec3 safeNormalize(vec3 v) {
    float len = length(v);
    return len > EPSILON ? v / len : vec3(0.0, 1.0, 0.0);
}

bool isValidVec3(vec3 v) {
    return !any(isnan(v)) && !any(isinf(v)) && all(greaterThanEqual(v, vec3(0.0)));
}

void createCoordinateFrame(vec3 N, out vec3 T, out vec3 B) {
    // Frisvad's method (more robust than cross with arbitrary vector)
    if (N.z < -0.9999999) {
        T = vec3(0.0, -1.0, 0.0);
        B = vec3(-1.0, 0.0, 0.0);
    } else {
        float a = 1.0 / (1.0 + N.z);
        float b = -N.x * N.y * a;
        T = vec3(1.0 - N.x * N.x * a, b, -N.x);
        B = vec3(b, 1.0 - N.y * N.y * a, -N.y);
    }
}

vec3 localToWorld(vec3 local, vec3 T, vec3 B, vec3 N) {
    return T * local.x + B * local.y + N * local.z;
}


// Cosine-weighted hemisphere sampling (Lambertian BRDF)
vec3 cosineSampleHemisphere(vec2 u) {
    float r = sqrt(u.x);
    float theta = TWO_PI * u.y;
    
    float x = r * cos(theta);
    float y = r * sin(theta);
    float z = sqrt(max(0.0, 1.0 - u.x));
    
    return vec3(x, y, z);
}

float cosineHemispherePDF(float cosTheta) {
    return cosTheta * INV_PI;
}

// GGX importance sampling
vec3 importanceSampleGGX(vec2 u, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    
    float phi = TWO_PI * u.x;
    float cosTheta = sqrt((1.0 - u.y) / (1.0 + (a2 - 1.0) * u.y));
    float sinTheta = sqrt(1.0 - cosTheta * cosTheta);
    
    return vec3(
        sinTheta * cos(phi),
        sinTheta * sin(phi),
        cosTheta
    );
}

// Uniform sphere sampling
vec3 uniformSampleSphere(vec2 u) {
    float z = 1.0 - 2.0 * u.x;
    float r = sqrt(max(0.0, 1.0 - z * z));
    float phi = TWO_PI * u.y;
    return vec3(r * cos(phi), r * sin(phi), z);
}

// Sample area light
vec3 sampleAreaLight(AreaLight light, vec2 u, out vec3 position, out float pdf) {
    vec2 uv = u * 2.0 - 1.0;  // [-1, 1]
    position = light.position + light.u * uv.x + light.v * uv.y;
    
    vec3 normal = normalize(cross(light.u, light.v));
    float area = length(light.u) * length(light.v) * 4.0;
    pdf = 1.0 / area;
    
    return normal;
}

// GGX Normal Distribution Function
float D_GGX(float NoH, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    float NoH2 = NoH * NoH;
    
    float denom = (NoH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;
    
    return a2 / max(denom, EPSILON);
}

// GGX PDF
float PDF_GGX(float NoH, float VoH, float roughness) {
    float D = D_GGX(NoH, roughness);
    return (D * NoH) / max(4.0 * VoH, EPSILON);
}

// Schlick Fresnel approximation
vec3 F_Schlick(float VoH, vec3 F0) {
    float f = pow(1.0 - VoH, 5.0);
    return F0 + (1.0 - F0) * f;
}

// Schlick Fresnel with roughness (energy conservation)
vec3 F_SchlickRoughness(float VoH, vec3 F0, float roughness) {
    float f = pow(1.0 - VoH, 5.0);
    return F0 + (max(vec3(1.0 - roughness), F0) - F0) * f;
}

// Smith GGX Geometry term (Height-Correlated)
float G_SmithGGX_Correlated(float NoV, float NoL, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    
    float GGXV = NoL * sqrt(NoV * NoV * (1.0 - a2) + a2);
    float GGXL = NoV * sqrt(NoL * NoL * (1.0 - a2) + a2);
    
    return 0.5 / max(GGXV + GGXL, EPSILON);
}

// Lambertian BRDF
vec3 BRDF_Lambertian(vec3 albedo) {
    return albedo * INV_PI;
}

// Cook-Torrance Specular BRDF (GGX)
vec3 BRDF_CookTorrance(vec3 albedo, float metallic, float roughness, 
                       float NoV, float NoL, float NoH, float VoH) {
    // Ensure minimum roughness
    roughness = max(roughness, MIN_ROUGHNESS);
    
    // Fresnel (F0 from albedo and metallic)
    vec3 F0 = mix(vec3(0.04), albedo, metallic);
    vec3 F = F_Schlick(VoH, F0);
    
    // Distribution (D) and Geometry (G)
    float D = D_GGX(NoH, roughness);
    float G = G_SmithGGX_Correlated(NoV, NoL, roughness);
    
    // Cook-Torrance BRDF = (D * F * G) / (4 * NoV * NoL)
    vec3 specular = (D * F * G) / max(4.0 * NoV * NoL, EPSILON);
    
    // Energy conservation (diffuse component)
    vec3 kS = F;  // Specular contribution
    vec3 kD = (1.0 - kS) * (1.0 - metallic);  // Diffuse contribution
    
    vec3 diffuse = kD * BRDF_Lambertian(albedo);
    
    return diffuse + specular;
}

float fresnelDielectric(float cosThetaI, float etaI, float etaT) {
    cosThetaI = clamp(cosThetaI, -1.0, 1.0);
    
    bool entering = cosThetaI > 0.0;
    if (!entering) {
        float temp = etaI;
        etaI = etaT;
        etaT = temp;
        cosThetaI = abs(cosThetaI);
    }
    
    float sinThetaI = sqrt(max(0.0, 1.0 - cosThetaI * cosThetaI));
    float sinThetaT = etaI / etaT * sinThetaI;
    
    // Total internal reflection
    if (sinThetaT >= 1.0) return 1.0;
    
    float cosThetaT = sqrt(max(0.0, 1.0 - sinThetaT * sinThetaT));
    
    float Rparl = ((etaT * cosThetaI) - (etaI * cosThetaT)) / 
                  ((etaT * cosThetaI) + (etaI * cosThetaT));
    float Rperp = ((etaI * cosThetaI) - (etaT * cosThetaT)) / 
                  ((etaI * cosThetaI) + (etaT * cosThetaT));
    
    return (Rparl * Rparl + Rperp * Rperp) / 2.0;
}

struct Ray {
    vec3 origin;
    vec3 direction;
};

Ray createRay(vec3 origin, vec3 direction) {
    Ray ray;
    ray.origin = origin;
    ray.direction = direction;
    return ray;
}

vec3 rayAt(Ray ray, float t) {
    return ray.origin + ray.direction * t;
}

struct HitRecord {
    bool hit;
    float t;
    vec3 point;
    vec3 normal;
    vec3 albedo;
    float metallic;
    float roughness;
    float ior;
    int materialType;
    vec3 emission;
    float emissionStrength;
    bool frontFace;
};

HitRecord createMiss() {
    HitRecord rec;
    rec.hit = false;
    rec.t = MAX_FLOAT;
    return rec;
}

void setFaceNormal(inout HitRecord rec, Ray ray, vec3 outwardNormal) {
    rec.frontFace = dot(ray.direction, outwardNormal) < 0.0;
    rec.normal = rec.frontFace ? outwardNormal : -outwardNormal;
}


bool intersectSphere(Ray ray, Sphere sphere, float tMin, float tMax, inout HitRecord rec) {
    vec3 oc = ray.origin - sphere.center;
    float a = dot(ray.direction, ray.direction);
    float halfB = dot(oc, ray.direction);
    float c = dot(oc, oc) - sphere.radius * sphere.radius;
    float discriminant = halfB * halfB - a * c;
    
    if (discriminant < 0.0) return false;
    
    float sqrtD = sqrt(discriminant);
    float root = (-halfB - sqrtD) / a;
    
    if (root < tMin || root > tMax) {
        root = (-halfB + sqrtD) / a;
        if (root < tMin || root > tMax) {
            return false;
        }
    }
    
    rec.t = root;
    rec.point = rayAt(ray, rec.t);
    vec3 outwardNormal = (rec.point - sphere.center) / sphere.radius;
    setFaceNormal(rec, ray, outwardNormal);
    
    rec.albedo = sphere.albedo;
    rec.metallic = sphere.metallic;
    rec.roughness = max(sphere.roughness, MIN_ROUGHNESS);
    rec.ior = sphere.ior;
    rec.materialType = sphere.materialType;
    rec.emission = sphere.emission * sphere.emissionStrength;
    rec.emissionStrength = sphere.emissionStrength;
    rec.hit = true;
    
    return true;
}

bool intersectPlane(Ray ray, Plane plane, float tMin, float tMax, inout HitRecord rec) {
    float denom = dot(plane.normal, ray.direction);
    
    if (abs(denom) < EPSILON) return false;
    
    float t = dot(plane.point - ray.origin, plane.normal) / denom;
    
    if (t < tMin || t > tMax) return false;
    
    rec.t = t;
    rec.point = rayAt(ray, rec.t);
    setFaceNormal(rec, ray, plane.normal);
    
    rec.albedo = plane.albedo;
    rec.metallic = plane.metallic;
    rec.roughness = max(plane.roughness, MIN_ROUGHNESS);
    rec.ior = 1.5;
    rec.materialType = plane.materialType;
    rec.emission = plane.emission * plane.emissionStrength;
    rec.emissionStrength = plane.emissionStrength;
    rec.hit = true;
    
    return true;
}

bool intersectCube(Ray ray, Cube cube, float tMin, float tMax, inout HitRecord rec) {
    vec3 halfSize = cube.size * 0.5;
    vec3 boxMin = cube.center - halfSize;
    vec3 boxMax = cube.center + halfSize;
    
    vec3 invDir = 1.0 / (ray.direction + vec3(EPSILON));
    vec3 t0 = (boxMin - ray.origin) * invDir;
    vec3 t1 = (boxMax - ray.origin) * invDir;
    
    vec3 tNear = min(t0, t1);
    vec3 tFar = max(t0, t1);
    
    float tEntry = max(max(tNear.x, tNear.y), tNear.z);
    float tExit = min(min(tFar.x, tFar.y), tFar.z);
    
    if (tEntry > tExit || tExit < tMin || tEntry > tMax) return false;
    
    float t = tEntry > tMin ? tEntry : tExit;
    if (t < tMin || t > tMax) return false;
    
    rec.t = t;
    rec.point = rayAt(ray, rec.t);
    
    // Determine face normal
    vec3 d = rec.point - cube.center;
    vec3 absD = abs(d / halfSize);
    vec3 normal;
    
    if (absD.x > absD.y && absD.x > absD.z) {
        normal = vec3(sign(d.x), 0.0, 0.0);
    } else if (absD.y > absD.x && absD.y > absD.z) {
        normal = vec3(0.0, sign(d.y), 0.0);
    } else {
        normal = vec3(0.0, 0.0, sign(d.z));
    }
    
    setFaceNormal(rec, ray, normal);
    
    rec.albedo = cube.albedo;
    rec.metallic = cube.metallic;
    rec.roughness = max(cube.roughness, MIN_ROUGHNESS);
    rec.ior = cube.ior;
    rec.materialType = cube.materialType;
    rec.emission = cube.emission * cube.emissionStrength;
    rec.emissionStrength = cube.emissionStrength;
    rec.hit = true;
    
    return true;
}

HitRecord intersectScene(Ray ray, float tMin, float tMax) {
    HitRecord closestRec = createMiss();
    closestRec.t = tMax;
    
    HitRecord tempRec;
    
    // Intersect all spheres
    for (int i = 0; i < u_numSpheres; i++) {
        if (intersectSphere(ray, u_spheres[i], tMin, closestRec.t, tempRec)) {
            closestRec = tempRec;
        }
    }
    
    // Intersect all planes
    for (int i = 0; i < u_numPlanes; i++) {
        if (intersectPlane(ray, u_planes[i], tMin, closestRec.t, tempRec)) {
            closestRec = tempRec;
        }
    }
    
    // Intersect all cubes
    for (int i = 0; i < u_numCubes; i++) {
        if (intersectCube(ray, u_cubes[i], tMin, closestRec.t, tempRec)) {
            closestRec = tempRec;
        }
    }
    
    return closestRec;
}

// Quick visibility test (for shadow rays)
bool isOccluded(Ray ray, float maxDist) {
    HitRecord rec = intersectScene(ray, EPSILON, maxDist - EPSILON);
    return rec.hit;
}

vec3 getSkyColor(vec3 direction) {
    float t = 0.5 * (direction.y + 1.0);
    vec3 skyTop = vec3(0.5, 0.7, 1.0);
    vec3 skyBottom = vec3(1.0, 1.0, 1.0);
    return mix(skyBottom, skyTop, t) * 1.5;
}

vec3 sampleDirectLighting(vec3 hitPoint, vec3 N, vec3 V, vec3 albedo, 
                         float metallic, float roughness, int materialType) {
    vec3 directLight = vec3(0.0);
    
    // Sample each area light
    for (int i = 0; i < u_numAreaLights; i++) {
        AreaLight light = u_areaLights[i];
        
        vec2 lightUV = random2();
        vec3 lightPos;
        float lightPDF;
        vec3 lightNormal = sampleAreaLight(light, lightUV, lightPos, lightPDF);
        
        vec3 L = lightPos - hitPoint;
        float distanceToLight = length(L);
        L = L / distanceToLight;
        
        // Check if light is above surface
        float NoL = dot(N, L);
        if (NoL <= 0.0) continue;
        
        // Shadow ray
        Ray shadowRay = createRay(hitPoint + N * EPSILON, L);
        if (isOccluded(shadowRay, distanceToLight)) continue;
        
        // Light contribution
        float lightNoL = dot(lightNormal, -L);
        if (lightNoL <= 0.0) continue;
        
        float area = length(light.u) * length(light.v) * 4.0;
        float solidAngle = (lightNoL * area) / max(distanceToLight * distanceToLight, EPSILON);
        
        // Evaluate BRDF
        vec3 H = normalize(V + L);
        float NoV = abs(dot(N, V)) + EPSILON;
        float NoH = clamp(dot(N, H), 0.0, 1.0);
        float VoH = clamp(dot(V, H), 0.0, 1.0);
        
        vec3 brdf;
        if (materialType == 0) {
            // Diffuse
            brdf = BRDF_Lambertian(albedo);
        } else if (materialType == 1) {
            // Metal (GGX)
            brdf = BRDF_CookTorrance(albedo, metallic, roughness, NoV, NoL, NoH, VoH);
        } else {
            // Glass - skip direct lighting (handled by refraction)
            continue;
        }
        
        vec3 Li = light.emission * light.intensity;
        directLight += brdf * Li * NoL * solidAngle / lightPDF;
    }
    
    return directLight;
}

vec3 pathTrace(Ray ray) {
    vec3 radiance = vec3(0.0);
    vec3 throughput = vec3(1.0);
    
    for (int bounce = 0; bounce < u_maxBounces; bounce++) {
        HitRecord rec = intersectScene(ray, EPSILON, MAX_FLOAT);
        
        // Ray escaped to sky
        if (!rec.hit) {
            radiance += throughput * getSkyColor(ray.direction);
            break;
        }
        
        // Add emission from hit surface
        if (rec.emissionStrength > 0.0) {
            radiance += throughput * rec.emission;
        }
        
        // Russian Roulette (after 3 bounces)
        if (bounce > 2) {
            float p = max(throughput.r, max(throughput.g, throughput.b));
            p = clamp(p, 0.05, 0.95);
            if (random() > p) break;
            throughput /= p;
        }
        
        vec3 N = rec.normal;
        vec3 V = -ray.direction;
        
        // Create coordinate frame
        vec3 T, B;
        createCoordinateFrame(N, T, B);

        
        if (rec.materialType == 0) {
            
            // Next Event Estimation (direct lighting)
            vec3 directLight = sampleDirectLighting(rec.point, N, V, rec.albedo, 
                                                   rec.metallic, rec.roughness, rec.materialType);
            radiance += throughput * directLight;
            
            // Sample BRDF (cosine-weighted hemisphere)
            vec2 u = random2();
            vec3 localDir = cosineSampleHemisphere(u);
            vec3 L = localToWorld(localDir, T, B, N);
            
            float NoL = dot(N, L);
            if (NoL <= 0.0) break;
            
            // BRDF
            vec3 brdf = BRDF_Lambertian(rec.albedo);
            float pdf = cosineHemispherePDF(NoL);
            
            // Update throughput
            throughput *= brdf * NoL / max(pdf, EPSILON);
            
            // Next ray
            ray = createRay(rec.point + N * EPSILON, L);
            
        } else if (rec.materialType == 1) {
            
            // Next Event Estimation
            vec3 directLight = sampleDirectLighting(rec.point, N, V, rec.albedo, 
                                                   rec.metallic, rec.roughness, rec.materialType);
            radiance += throughput * directLight;
            
            // Importance sample GGX
            vec2 u = random2();
            vec3 localH = importanceSampleGGX(u, rec.roughness);
            vec3 H = localToWorld(localH, T, B, N);
            vec3 L = reflect(-V, H);
            
            float NoL = dot(N, L);
            if (NoL <= 0.0) break;
            
            float NoV = abs(dot(N, V)) + EPSILON;
            float NoH = clamp(dot(N, H), 0.0, 1.0);
            float VoH = clamp(dot(V, H), 0.0, 1.0);
            
            // BRDF
            vec3 brdf = BRDF_CookTorrance(rec.albedo, rec.metallic, rec.roughness, 
                                         NoV, NoL, NoH, VoH);
            
            // PDF
            float pdf = PDF_GGX(NoH, VoH, rec.roughness);
            
            // Update throughput
            throughput *= brdf * NoL / max(pdf, EPSILON);
            
            // Next ray
            ray = createRay(rec.point + N * EPSILON, L);
            
        } else if (rec.materialType == 2) {
            
            vec3 outwardNormal = rec.frontFace ? rec.normal : -rec.normal;
            float etaI = rec.frontFace ? 1.0 : rec.ior;
            float etaT = rec.frontFace ? rec.ior : 1.0;
            float eta = etaI / etaT;
            
            float cosTheta = min(dot(-ray.direction, outwardNormal), 1.0);
            float sinTheta = sqrt(1.0 - cosTheta * cosTheta);
            
            bool cannotRefract = (eta * sinTheta) > 1.0;
            
            // Fresnel
            float F = fresnelDielectric(cosTheta, etaI, etaT);
            
            vec3 direction;
            
            if (cannotRefract || random() < F) {
                // Reflect
                direction = reflect(ray.direction, outwardNormal);
                ray = createRay(rec.point + outwardNormal * EPSILON, direction);
            } else {
                // Refract
                direction = refract(ray.direction, outwardNormal, eta);
                ray = createRay(rec.point - outwardNormal * EPSILON, direction);
            }
            
            // Glass absorbs no light (for clear glass)
            throughput *= rec.albedo;
            
        } else {
            // Unknown material
            break;
        }
        
        // Safety: clamp throughput to prevent fireflies
        throughput = clamp(throughput, vec3(0.0), vec3(10.0));
        radiance = clamp(radiance, vec3(0.0), vec3(100.0));
        
        // Early termination if throughput is too low
        if (max(throughput.r, max(throughput.g, throughput.b)) < 0.001) {
            break;
        }
    }
    
    return radiance;
}

void main() {
    // Screen-space UV with correct aspect ratio
    vec2 uv = (gl_FragCoord.xy / u_resolution) * 2.0 - 1.0;
    uv.x *= u_resolution.x / u_resolution.y;
    
    // Initialize RNG with blue noise-like seed
    g_seed = uint(gl_FragCoord.x) * 1973u + 
             uint(gl_FragCoord.y) * 9277u + 
             uint(u_frameIndex) * 26699u +
             uint(u_time * 1000.0) * 18313u;
    g_seed = pcg_hash(g_seed);
    
    vec3 totalRadiance = vec3(0.0);
    
    // Stratified sampling (reduce variance)
    int sqrtSPP = int(sqrt(float(u_samplesPerPixel)));
    sqrtSPP = max(sqrtSPP, 1);
    int actualSPP = sqrtSPP * sqrtSPP;
    
    for (int s = 0; s < actualSPP; s++) {
        // Stratified jitter
        int sx = s % sqrtSPP;
        int sy = s / sqrtSPP;
        
        float jitterX = (float(sx) + random()) / float(sqrtSPP);
        float jitterY = (float(sy) + random()) / float(sqrtSPP);
        
        vec2 jitter = (vec2(jitterX, jitterY) - 0.5) / u_resolution;
        vec2 pixelUV = uv + jitter;
        
        // Generate camera ray
        float tanHalfFov = tan(radians(u_fov * 0.5));
        vec3 rayDir = normalize(
            pixelUV.x * tanHalfFov * u_cameraRight +
            pixelUV.y * tanHalfFov * u_cameraUp +
            u_cameraDir
        );
        
        Ray ray = createRay(u_cameraPos, rayDir);
        
        // Trace path
        vec3 sampleRadiance = pathTrace(ray);
        
        // Validate result
        if (isValidVec3(sampleRadiance)) {
            totalRadiance += sampleRadiance;
        }
    }
    
    // Average samples
    totalRadiance /= float(actualSPP);
    
    // Output HDR radiance (tone mapping happens in post-process)
    FragColor = vec4(totalRadiance, 1.0);
}