static const char rife_endpoint_regrid_comp_data[] = R"glsl(#version 450

#if NCNN_fp16_storage
#extension GL_EXT_shader_16bit_storage: require
#endif

layout (binding = 0) readonly buffer flow_blob { sfpvec4 flow_blob_data[]; };
layout (binding = 1) writeonly buffer endpoint_blob { vec4 endpoint_blob_data[]; };

layout (push_constant) uniform parameter
{
int physical_w;
int width;
int height;
int iterations;

float max_residual;
float min_jacobian;
float max_step;
float max_reciprocal_error;
} p;

bool finite2(vec2 value)
{
return !any(isnan(value)) && !any(isinf(value));
}

bool finite4(vec4 value)
{
return !any(isnan(value)) && !any(isinf(value));
}

bool inside(vec2 position)
{
return position.x >= 0.f && position.y >= 0.f &&
position.x <= float(p.width - 1) && position.y <= float(p.height - 1);
}

bool sample_flow(vec2 position, out vec4 value, out mat2 gradient0, out mat2 gradient1)
{
if (!inside(position))
return false;

ivec2 base = ivec2(floor(position));
ivec2 next = min(base + ivec2(1), ivec2(p.width - 1, p.height - 1));
vec2 alpha = position - vec2(base);

vec4 v00 = vec4(buffer_ld4(flow_blob_data, base.y * p.physical_w + base.x));
vec4 v10 = vec4(buffer_ld4(flow_blob_data, base.y * p.physical_w + next.x));
vec4 v01 = vec4(buffer_ld4(flow_blob_data, next.y * p.physical_w + base.x));
vec4 v11 = vec4(buffer_ld4(flow_blob_data, next.y * p.physical_w + next.x));
if (!finite4(v00) || !finite4(v10) || !finite4(v01) || !finite4(v11))
return false;

vec4 top = mix(v00, v10, alpha.x);
vec4 bottom = mix(v01, v11, alpha.x);
value = mix(top, bottom, alpha.y);

vec4 dx = mix(v10 - v00, v11 - v01, alpha.y);
vec4 dy = mix(v01 - v00, v11 - v10, alpha.x);
gradient0 = mat2(dx.xy, dy.xy);
gradient1 = mat2(dx.zw, dy.zw);
return finite4(value);
}

bool solve_midpoint(vec2 endpoint, bool forward, out vec2 midpoint, out vec4 flow)
{
mat2 gradient0;
mat2 gradient1;
if (!sample_flow(endpoint, flow, gradient0, gradient1))
return false;

midpoint = endpoint - (forward ? flow.zw : flow.xy);
for (int iteration = 0; iteration < p.iterations; iteration++)
{
if (!sample_flow(midpoint, flow, gradient0, gradient1))
return false;

vec2 anchor_flow = forward ? flow.zw : flow.xy;
mat2 gradient = forward ? gradient1 : gradient0;
vec2 residual = midpoint + anchor_flow - endpoint;
mat2 jacobian = mat2(1.f + gradient[0][0], gradient[0][1],
gradient[1][0], 1.f + gradient[1][1]);
float jacobian_det = determinant(jacobian);
vec2 step;
if (isnan(jacobian_det) || isinf(jacobian_det) || abs(jacobian_det) < p.min_jacobian)
{
step = residual;
}
else
{
mat2 inverse_jacobian = mat2(jacobian[1][1], -jacobian[0][1],
-jacobian[1][0], jacobian[0][0]) / jacobian_det;
step = inverse_jacobian * residual;
}

float step_length = length(step);
if (!finite2(step) || isnan(step_length) || isinf(step_length))
return false;
if (step_length > p.max_step)
step *= p.max_step / step_length;
midpoint -= step;
}

if (!sample_flow(midpoint, flow, gradient0, gradient1))
return false;
vec2 anchor_flow = forward ? flow.zw : flow.xy;
mat2 gradient = forward ? gradient1 : gradient0;
vec2 residual = midpoint + anchor_flow - endpoint;
mat2 jacobian = mat2(1.f + gradient[0][0], gradient[0][1],
gradient[1][0], 1.f + gradient[1][1]);
float jacobian_det = determinant(jacobian);
return finite2(residual) && dot(residual, residual) <= p.max_residual * p.max_residual &&
!isnan(jacobian_det) && !isinf(jacobian_det) && jacobian_det >= p.min_jacobian;
}

void main()
{
int x = int(gl_GlobalInvocationID.x);
int y = int(gl_GlobalInvocationID.y);
if (x >= p.width || y >= p.height)
return;

vec2 endpoint = vec2(x, y);
float invalid = uintBitsToFloat(0x7fc00000u);
vec4 displacement = vec4(invalid);
vec2 midpoint;
vec4 flow;

if (solve_midpoint(endpoint, false, midpoint, flow))
{
vec2 reference = midpoint + flow.zw;
vec2 reciprocal_midpoint;
vec4 reciprocal_flow;
if (inside(reference) && solve_midpoint(reference, true, reciprocal_midpoint, reciprocal_flow) &&
distance(reciprocal_midpoint, midpoint) <= p.max_reciprocal_error)
displacement.xy = reference - endpoint;
}

if (solve_midpoint(endpoint, true, midpoint, flow))
{
vec2 reference = midpoint + flow.xy;
vec2 reciprocal_midpoint;
vec4 reciprocal_flow;
if (inside(reference) && solve_midpoint(reference, false, reciprocal_midpoint, reciprocal_flow) &&
distance(reciprocal_midpoint, midpoint) <= p.max_reciprocal_error)
displacement.zw = reference - endpoint;
}

endpoint_blob_data[y * p.width + x] = displacement;
}
)glsl";
