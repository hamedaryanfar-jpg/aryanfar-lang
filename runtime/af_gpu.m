// Aryanfar Programming Language — Created by Hemed Aryanfar (2026-12-25)
// Native Apple Silicon GPU / Metal + Accelerate Runtime
#import <Metal/Metal.h>
#import <Foundation/Foundation.h>
#include <Accelerate/Accelerate.h>
#include <string.h>

static char af_gpu_name_buf[256] = "CPU-SIMD (Accelerate)";
static int af_gpu_initialized = 0;
static id<MTLDevice> af_mtl_device = nil;
static id<MTLCommandQueue> af_mtl_queue = nil;
static id<MTLComputePipelineState> af_mtl_mul_pso = nil;

static void af_gpu_init(void) {
    if (af_gpu_initialized) return;
    af_gpu_initialized = 1;
    @autoreleasepool {
        af_mtl_device = MTLCreateSystemDefaultDevice();
        if (af_mtl_device) {
            const char* name = [[af_mtl_device name] UTF8String];
            if (name) {
                strncpy(af_gpu_name_buf, name, sizeof(af_gpu_name_buf) - 1);
                af_gpu_name_buf[sizeof(af_gpu_name_buf) - 1] = '\0';
            }
            af_mtl_queue = [af_mtl_device newCommandQueue];
            NSString* msl = @
                "#include <metal_stdlib>\n"
                "using namespace metal;\n"
                "kernel void af_mul(device const float* a [[buffer(0)]],\n"
                "                    device const float* b [[buffer(1)]],\n"
                "                    device float* out [[buffer(2)]],\n"
                "                    uint id [[thread_position_in_grid]]) {\n"
                "    out[id] = a[id] * b[id];\n"
                "}\n";
            NSError* err = nil;
            id<MTLLibrary> lib = [af_mtl_device newLibraryWithSource:msl options:nil error:&err];
            if (lib) {
                id<MTLFunction> fn = [lib newFunctionWithName:@"af_mul"];
                if (fn) {
                    af_mtl_mul_pso = [af_mtl_device newComputePipelineStateWithFunction:fn error:&err];
                }
            }
        }
    }
}

const char* af_gpu_device_name(void) {
    af_gpu_init();
    return af_gpu_name_buf;
}

double af_gpu_dot(const double* a, const double* b, int n) {
    af_gpu_init();
    if (n <= 0) return 0.0;

    // Smart hardware dispatch:
    // - Small vectors (< 2048): Apple Accelerate vDSP (AMX/SIMD coprocessor, zero dispatch latency)
    // - Large vectors (>= 2048) with Metal available: real Metal GPU compute shader
    if (n >= 2048 && af_mtl_device && af_mtl_queue && af_mtl_mul_pso) {
        @autoreleasepool {
            size_t bytes = (size_t)n * sizeof(float);
            id<MTLBuffer> bufA = [af_mtl_device newBufferWithLength:bytes options:MTLResourceStorageModeShared];
            id<MTLBuffer> bufB = [af_mtl_device newBufferWithLength:bytes options:MTLResourceStorageModeShared];
            id<MTLBuffer> bufO = [af_mtl_device newBufferWithLength:bytes options:MTLResourceStorageModeShared];
            float* fa = (float*)[bufA contents];
            float* fb = (float*)[bufB contents];
            for (int i = 0; i < n; ++i) { fa[i] = (float)a[i]; fb[i] = (float)b[i]; }

            id<MTLCommandBuffer> cmd = [af_mtl_queue commandBuffer];
            id<MTLComputeCommandEncoder> enc = [cmd computeCommandEncoder];
            [enc setComputePipelineState:af_mtl_mul_pso];
            [enc setBuffer:bufA offset:0 atIndex:0];
            [enc setBuffer:bufB offset:0 atIndex:1];
            [enc setBuffer:bufO offset:0 atIndex:2];
            MTLSize grid = MTLSizeMake((NSUInteger)n, 1, 1);
            NSUInteger w = af_mtl_mul_pso.maxTotalThreadsPerThreadgroup;
            if (w > (NSUInteger)n) w = (NSUInteger)n;
            [enc dispatchThreads:grid threadsPerThreadgroup:MTLSizeMake(w, 1, 1)];
            [enc endEncoding];
            [cmd commit];
            [cmd waitUntilCompleted];

            float* fo = (float*)[bufO contents];
            double acc = 0.0;
            for (int i = 0; i < n; ++i) acc += (double)fo[i];
            return acc;
        }
    }

    double result = 0.0;
    vDSP_dotprD(a, 1, b, 1, &result, (vDSP_Length)n);
    return result;
}
