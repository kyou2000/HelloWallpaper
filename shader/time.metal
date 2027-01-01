#include <metal_stdlib>
using namespace metal;

// 时间控件

struct PC{
    float2 anchorPx;
    float scale;
};

struct Vertex{
    float2 position; // 相对位置
    float4 color;
};

struct VertexOut {
    float4 position [[position]];
    float4 color;
};

vertex VertexOut vertexMain(uint vertexId [[vertex_id]],
                               const device Vertex* verts [[buffer(0)]],
                               constant PC& pc [[buffer(1)]]){
    Vertex v = verts[vertexId];
    VertexOut out;
    float2 px = pc.anchorPx + v.position * pc.scale;
    float x = 2.0 * px.x - 1.0;
    float y = 1.0 - 2.0 * px.y;
    out.position = float4(x, y, 0.0, 1.0);
    out.color = v.color;
    return out;
}

fragment float4 fragmentMain(VertexOut in [[stage_in]]){
    return in.color;
}