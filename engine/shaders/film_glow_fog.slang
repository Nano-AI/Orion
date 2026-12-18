// Film's Glow and Fog: the optics in front of the film, in scene-linear
// light, ahead of the stock's exposure matrix and curves.
//
// research/film-emulation.md §6. Both are linear in the scene's light and
// move it rather than add it, so a flat field leaves exactly as it came, and
// what they look like is decided by the scene's dynamic range and the
// stock's toe and shoulder downstream — no threshold, no key, no mask:
//
//   glow: out = (1 − k)·c + k·(PSF ∗ c)    a diffusion filter: a share k of
//         every ray is scattered into the point-spread function, two
//         Gaussians standing in for Spencer et al. 1995's narrow core and
//         wide skirt (the film:glow chain)
//   fog:  out = t·out + (1 − t)·A          Koschmieder's model, t = 1 − fog,
//         the airlight A the scene's own light blurred wide (the film:fog
//         passes, which continue the glow chain), so it takes the colour of
//         the light that is there
//
// The air comes before the filter; applying it second gives the same light
// because A is far wider than the PSF (PSF ∗ A ≈ A), and either way the
// direct image keeps (1 − k)·t of its weight, which never reaches 0.

struct FilmGlowFogParams
{
    uint2 size;
    uint2 grid;     // the chain's size
    float glow;     // k, 0 off
    float fog;      // 1 − t, 0 off
    float wide;     // the wide Gaussian's share of the PSF
    float _pad;
};

float3 lift(Texture2D<float4> t, uint2 at, uint2 full, uint2 small)
{
    // Pixel centres on both grids, as film.slang lifts its halation.
    const float2 q = (float2(at) + 0.5f) * float2(small) / float2(full) - 0.5f;
    const float2 maxCoord = float2(small) - 1.0f;
    const float2 c = clamp(q, float2(0.0f, 0.0f), maxCoord);
    const int2 i0 = int2(floor(c));
    const int2 i1 = min(i0 + int2(1, 1), int2(maxCoord));
    const float2 f = c - float2(i0);
    const float3 a = lerp(t[int2(i0.x, i0.y)].rgb, t[int2(i1.x, i0.y)].rgb, f.x);
    const float3 b = lerp(t[int2(i0.x, i1.y)].rgb, t[int2(i1.x, i1.y)].rgb, f.x);
    return lerp(a, b, f.y);
}

[shader("compute")]
[numthreads(16, 16, 1)]
void filmGlowFog(uint3 tid : SV_DispatchThreadID,
                 uniform Texture2D<float4>   src,
                 uniform Texture2D<float4>   glowNarrow,
                 uniform Texture2D<float4>   glowWide,
                 uniform Texture2D<float4>   airlight,
                 uniform RWTexture2D<float4> dst,
                 uniform ConstantBuffer<FilmGlowFogParams> p)
{
    if (tid.x >= p.size.x || tid.y >= p.size.y) return;

    const float4 here = src[tid.xy];
    const float3 c = here.rgb;
    float3 out = c;

    if (p.glow > 0.0f)
    {
        const float3 spread = lerp(lift(glowNarrow, tid.xy, p.size, p.grid),
                                   lift(glowWide, tid.xy, p.size, p.grid), p.wide);
        out += p.glow * (spread - c);
    }
    if (p.fog > 0.0f)
        out += p.fog * (lift(airlight, tid.xy, p.size, p.grid) - out);

    dst[tid.xy] = float4(out, here.a);
}
