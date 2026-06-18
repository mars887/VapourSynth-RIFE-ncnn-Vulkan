static const char rife_v4_ensemble_comp_data[] = R"glsl(#version 450

#if NCNN_fp16_storage
#extension GL_EXT_shader_16bit_storage: require
#endif

layout (binding = 0) buffer primary_flow_blob { sfpvec4 primary_flow_blob_data[]; };
layout (binding = 1) readonly buffer reverse_flow_blob { sfpvec4 reverse_flow_blob_data[]; };

layout (push_constant) uniform parameter
{
int w;
int h;
} p;

void main()
{
int gx = int(gl_GlobalInvocationID.x);
int gy = int(gl_GlobalInvocationID.y);
if (gx >= p.w || gy >= p.h)
return;

int index = gy * p.w + gx;
afpvec4 primary = buffer_ld4(primary_flow_blob_data, index);
afpvec4 reverse = buffer_ld4(reverse_flow_blob_data, index);
afpvec4 aligned_reverse = reverse.zwxy;
buffer_st4(primary_flow_blob_data, index, (primary + aligned_reverse) * afp(0.5f));
}
)glsl";
