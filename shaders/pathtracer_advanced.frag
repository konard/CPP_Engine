#version 450 core

// ========================================
// PRODUCTION QUALITY PBR PATH TRACER
// Based on: PBRT, Physically Based Rendering
// ========================================

out vec4 FragColor;
in vec2 v_texCoord;

// Camera
uniform vec3 u_cameraPos;
uniform mat4 u_cameraToWorld;
uniform mat4 u_invProjection;

// Rendering
uniform int u_samplesPerPixel;
uniform int u_maxBounces;
uniform int u_frameIndex;
uniform vec2 u_resolution;
uniform int u_randomSeed;

// Scene
uniform int u_numSpheres;
uniform int u_numPlanes;
uniform int u_numCubes;

struct Material {
    vec3 albedo;
    float metallic;
    float roughness;
    float ior;
    vec3 emission;
    float emission_strength;
    int type;
};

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

uniform Sphere u_spheres[64];
uniform Plane u_planes[64];
uniform Cube u_cubes[64];

// Lighting
uniform int u_numLights;
uniform int u_useHDRI;
uniform sampler2D u_hdriTexture;
uniform float u_hdriIntensity;
uniform float u_hdriRotation;

struct AreaLight {
    vec3 position;
    vec3 u_axis;
    vec3 v_axis;
    vec3 emission;
    float width;
    float height;
};

uniform AreaLight u_areaLights[16];

// ========================================
// MATH CONSTANTS & HELPERS
// ========================================

const float PI = 3.14159265359;
const float TWO_PI = 6.28318530718;
const float INV_PI = 0.31830988618;
const float EPSILON = 0.001;
const float RAY_TMIN = 0.0001;
const float RAY_TMAX = 10000.0;

// ========================================
// RANDOM NUMBER GENERATOR (PCG)
// ========================================

uint g_rngState;

void initRNG(uvec2 pixel, int frame) {
    g_rngState = pixel.x + pixel.y * 1920u + uint(frame) * 719393u;
}

uint pcg_hash() {
    g_rngState = g_rngState * 747796405u + 2891336453u;
    uint word = ((g_rngState >> ((g_rngState >> 28u) + 4u)) ^ g_rngState) * 277803737u;
    return (word >> 22u) ^ word;
}

float rand() {
    return float(pcg_hash()) * (1.0 / 4294967296.0);
}

vec2 rand2() {
    return vec2(rand(), rand());
}

vec3 rand3() {
    return vec3(rand(), rand(), rand());
}

// ========================================
// COORDINATE SYSTEMS & SAMPLING
// ========================================

void createCoordinateSystem(vec3 N, out vec3 Nt, out vec3 Nb) {
    if (abs(N.x) > abs(N.y)) {
        Nt = vec3(N.z, 0, -N.x) / sqrt(N.x * N.x + N.z * N.z);
    } else {
        Nt = vec3(0, -N.z, N.y) / sqrt(N.y * N.y + N.z * N.z);
    }
    Nb = cross(N, Nt);
}

vec3 toWorld(vec3 v, vec3 N) {
    vec3 Nt, Nb;
    createCoordinateSystem(N, Nt, Nb);
    return v.x * Nt + v.y * Nb + v.z * N;
}

// Uniform sphere sampling
vec3 sampleUniformSphere() {
    float z = 1.0 - 2.0 * rand();
    float r = sqrt(max(0.0, 1.0 - z * z));
    float phi = TWO_PI * rand();
    return vec3(r * cos(phi), r * sin(phi), z);
}

// Cosine-weighted hemisphere sampling
vec3 sampleCosineHemisphere() {
    vec2 r = rand2();
    float phi = TWO_PI * r.x;
    float cosTheta = sqrt(r.y);
    float sinTheta = sqrt(1.0 - r.y);
    return vec3(cos(phi) * sinTheta, sin(phi) * sinTheta, cosTheta);
}

float cosineHemispherePDF(float cosTheta) {
    return cosTheta * INV_PI;
}

// GGX importance sampling
vec3 sampleGGX(vec3 N, float roughness) {
    float alpha = roughness * roughness;
    float alpha2 = alpha * alpha;
    
    vec2 r = rand2();
    float phi = TWO_PI * r.x;
    float cosTheta = sqrt((1.0 - r.y) / (1.0 + (alpha2 - 1.0) * r.y));
    float sinTheta = sqrt(1.0 - cosTheta * cosTheta);
    
    vec3 H = vec3(cos(phi) * sinTheta, sin(phi) * sinTheta, cosTheta);
    return toWorld(H, N);
}

float ggxPDF(float NdotH, float HdotV, float roughness) {
    float alpha = roughness * roughness;
    float alpha2 = alpha * alpha;
    float NdotH2 = NdotH * NdotH;
    
    float denom = NdotH2 * (alpha2 - 1.0) + 1.0;
    float D = alpha2 / (PI * denom * denom);
    
    return D * NdotH / (4.0 * HdotV);
}

// ========================================
// BRDF FUNCTIONS
// ========================================

// Fresnel-Schlick
vec3 fresnelSchlick(float cosTheta, vec3 F0) {
    float t = pow(1.0 - cosTheta, 5.0);
    return F0 + (1.0 - F0) * t;
}

// GGX Distribution (Trowbridge-Reitz)
float distributionGGX(float NdotH, float roughness) {
    float alpha = roughness * roughness;
    float alpha2 = alpha * alpha;
    float NdotH2 = NdotH * NdotH;
    
    float denom = NdotH2 * (alpha2 - 1.0) + 1.0;
    return alpha2 / (PI * denom * denom);
}

// Smith's geometry term with GGX
float geometrySchlickGGX(float NdotV, float roughness) {
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;
    return NdotV / (NdotV * (1.0 - k) + k);
}

float geometrySmith(float NdotV, float NdotL, float roughness) {
    return geometrySchlickGGX(NdotV, roughness) * geometrySchlickGGX(NdotL, roughness);
}

// Cook-Torrance BRDF
vec3 evaluateBRDF(vec3 V, vec3 L, vec3 N, Material mat) {
    vec3 H = normalize(V + L);
    
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float NdotH = max(dot(N, H), 0.0);
    float HdotV = max(dot(H, V), 0.0);
    
    vec3 F0 = mix(vec3(0.04), mat.albedo, mat.metallic);
    
    // Fresnel
    vec3 F = fresnelSchlick(HdotV, F0);
    
    // Distribution
    float D = distributionGGX(NdotH, mat.roughness);
    
    // Geometry
    float G = geometrySmith(NdotV, NdotL, mat.roughness);
    
    // Specular
    vec3 specular = (D * G * F) / max(4.0 * NdotV * NdotL, 0.001);
    
    // Energy conservation
    vec3 kD = (1.0 - F) * (1.0 - mat.metallic);
    
    // Diffuse (Lambertian)
    vec3 diffuse = kD * mat.albedo * INV_PI;
    
    return diffuse + specular;
}

// Sample BRDF with importance sampling
vec3 sampleBRDF(vec3 V, vec3 N, Material mat, out vec3 L, out float pdf) {
    float alpha = mat.roughness * mat.roughness;
    
    // Choose between diffuse and specular based on metallic
    float specularChance = 0.5 + 0.5 * mat.metallic;
    
    if (rand() < specularChance) {
        // Sample GGX specular
        vec3 H = sampleGGX(N, mat.roughness);
        L = reflect(-V, H);
        
        if (dot(L, N) <= 0.0) {
            pdf = 0.0;
            return vec3(0.0);
        }
        
        float NdotH = max(dot(N, H), 0.0);
        float HdotV = max(dot(H, V), 0.0);
        
        pdf = ggxPDF(NdotH, HdotV, mat.roughness) / specularChance;
    } else {
        // Sample cosine-weighted diffuse
        vec3 localL = sampleCosineHemisphere();
        L = toWorld(localL, N);
        
        float NdotL = max(dot(N, L), 0.0);
        pdf = cosineHemispherePDF(NdotL) / (1.0 - specularChance);
    }
    
    return evaluateBRDF(V, L, N, mat);
}

// ========================================
// RAY TRACING
// ========================================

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

bool intersectScene(Ray ray, float tMin, float tMax, out HitRecord rec) {
    rec.hit = false;
    float closest = tMax;
    HitRecord tempRec;
    
    for (int i = 0; i < u_numSpheres; i++) {
        if (intersectSphere(ray, u_spheres[i], tMin, closest, tempRec)) {
            closest = tempRec.t;
            rec = tempRec;
        }
    }
    
    for (int i = 0; i < u_numPlanes; i++) {
        if (intersectPlane(ray, u_planes[i], tMin, closest, tempRec)) {
            closest = tempRec.t;
            rec = tempRec;
        }
    }
    
    for (int i = 0; i < u_numCubes; i++) {
        if (intersectCube(ray, u_cubes[i], tMin, closest, tempRec)) {
            closest = tempRec.t;
            rec = tempRec;
        }
    }
    
    return rec.hit;
}

// ========================================
// LIGHTING
// ========================================

vec3 sampleHDRI(vec3 direction) {
    if (u_useHDRI == 0) {
        float t = direction.y * 0.5 + 0.5;
        vec3 skyTop = vec3(0.5, 0.7, 1.0) * 0.4;
        vec3 skyHorizon = vec3(0.8, 0.9, 1.0) * 0.6;
        return mix(skyHorizon, skyTop, t) * 0.5;
    }
    
    float phi = atan(direction.z, direction.x) + u_hdriRotation;
    float theta = acos(clamp(direction.y, -1.0, 1.0));
    vec2 uv = vec2(phi / TWO_PI + 0.5, theta / PI);
    return texture(u_hdriTexture, uv).rgb * u_hdriIntensity;
}

vec3 sampleAreaLight(vec3 hitPoint, AreaLight light, out float pdf) {
    vec2 r = rand2() - 0.5;
    vec3 samplePoint = light.position + r.x * light.width * light.u_axis + 
                                       r.y * light.height * light.v_axis;
    
    vec3 toLight = samplePoint - hitPoint;
    float distSq = dot(toLight, toLight);
    vec3 L = normalize(toLight);
    
    vec3 lightNormal = normalize(cross(light.u_axis, light.v_axis));
    float cosTheta = abs(dot(L, lightNormal));
    
    float area = light.width * light.height;
    pdf = distSq / (cosTheta * area);
    
    return samplePoint;
}

// ========================================
// PATH TRACING
// ========================================

vec3 trace(Ray ray) {
    vec3 radiance = vec3(0.0);
    vec3 throughput = vec3(1.0);
    
    for (int bounce = 0; bounce < u_maxBounces; bounce++) {
        HitRecord rec;
        
        if (!intersectScene(ray, RAY_TMIN, RAY_TMAX, rec)) {
            radiance += throughput * sampleHDRI(ray.direction);
            break;
        }
        
        // Emission
        if (length(rec.mat.emission) > 0.001) {
            radiance += throughput * rec.mat.emission * rec.mat.emission_strength;
            break;
        }
        
        // Russian roulette
        if (bounce > 3) {
            float p = max(throughput.x, max(throughput.y, throughput.z));
            if (rand() > p) break;
            throughput /= p;
        }
        
        // Sample BRDF
        vec3 V = -ray.direction;
        vec3 L;
        float pdf;
        vec3 brdf = sampleBRDF(V, rec.normal, rec.mat, L, pdf);
        
        if (pdf < 0.0001) break;
        
        float NdotL = max(dot(rec.normal, L), 0.0);
        throughput *= brdf * NdotL / pdf;
        
        // Next ray
        ray.origin = rec.point + rec.normal * EPSILON;
        ray.direction = L;
    }
    
    return radiance;
}

// ========================================
// MAIN
// ========================================

void main() {
    initRNG(uvec2(gl_FragCoord.xy), u_frameIndex + u_randomSeed);
    
    vec3 color = vec3(0.0);
    
    for (int s = 0; s < u_samplesPerPixel; s++) {
        vec2 jitter = rand2() - 0.5;
        vec2 uv = (gl_FragCoord.xy + jitter) / u_resolution;
        uv = uv * 2.0 - 1.0;
        
        vec4 target = u_invProjection * vec4(uv, 1.0, 1.0);
        vec3 rayDir = normalize((u_cameraToWorld * vec4(normalize(target.xyz), 0.0)).xyz);
        
        Ray ray;
        ray.origin = u_cameraPos;
        ray.direction = rayDir;
        
        color += trace(ray);
    }
    
    color /= float(u_samplesPerPixel);
    
    // Firefly clamping
    float maxComponent = max(color.r, max(color.g, color.b));
    if (maxComponent > 10.0) {
        color *= 10.0 / maxComponent;
    }
    
    // Safety checks
    if (any(isnan(color)) || any(isinf(color))) {
        color = vec3(0.0);
    }
    
    color = clamp(color, 0.0, 100.0);
    
    FragColor = vec4(color, 1.0);
}