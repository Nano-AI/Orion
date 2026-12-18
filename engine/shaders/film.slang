// Film emulation — expose, develop, scan, in scene-linear light.
//
// research/film-emulation.md. The stock's data and the table this reads are
// made on the host (FilmStocks.h, FilmModel.cpp); this is the per-pixel half,
// and FilmModel.cpp's `reference` is the same arithmetic in C++, which the
// parity test holds this to.
//
//   1. expose: the emulsion's spectral response, a 3x3 from the datasheets'
//      sensitivity curves, after the stock's own softness (its MTF, as a
//      Gaussian — at preview sizes it is under a pixel and skipped)
//   2. halation: light back off the base, from the wide blur the `film:halo`
//      chain made, mixed into the red and green layers. A flat field is left
//      exactly as it was: (E + a·E) / (1 + a) = E
//   3. develop: density from the H&D table, stored already normalised to
//      exposure-equivalent units about mid-grey
//   4. interimage: each layer pushed from the mean of the three
//   5. scan: a negative inverted with its base removed; a slide read with the
//      projection's extra contrast, clear film at the scanner's white

struct FilmParams
{
    float4 m0;          // exposure rows: red-, green-, blue-sensitive layer
    float4 m1;
    float4 m2;
    float4 halo;        // per layer: share of the halation blur, w unused
    float4 scan;        // per layer: the scan's constant (FilmModel.h)
    uint2  size;
    uint2  haloSize;    // 0 when halation is off
    float  midLogH;
    float  lutLo;
    float  lutSpan;
    float  amount;
    float  interimage;
    float  blurSigma;   // pixels; under 0.3 the stock's softness is skipped
    uint   kind;        // 0 negative, 1 slide, 2 black-and-white
    float  reversalContrast;
};

float3 haloAt(Texture2D<float4> halo, uint2 at, uint2 full, uint2 small)
{
    // Pixel centres on both grids, as develop_linear.slang lifts its guide.
    const float2 q = (float2(at) + 0.5f) * float2(small) / float2(full) - 0.5f;
    const float2 maxCoord = float2(small) - 1.0f;
    const float2 c = clamp(q, float2(0.0f, 0.0f), maxCoord);
    const int2 i0 = int2(floor(c));
    const int2 i1 = min(i0 + int2(1, 1), int2(maxCoord));
    const float2 f = c - float2(i0);
    const float3 a = lerp(halo[int2(i0.x, i0.y)].rgb, halo[int2(i1.x, i0.y)].rgb, f.x);
    const float3 b = lerp(halo[int2(i0.x, i1.y)].rgb, halo[int2(i1.x, i1.y)].rgb, f.x);
    return lerp(a, b, f.y);
}

float lutAt(Texture2D<float4> lut, int layer, float logH, FilmParams p)
{
    const float u = saturate((logH - p.lutLo) / p.lutSpan);
    const float f = u * 255.0f;
    const uint i0 = min(uint(f), 254u);
    const float w = f - float(i0);
    return lerp(lut[int2(int(i0), 0)][layer], lut[int2(int(i0) + 1, 0)][layer], w);
}

[shader("compute")]
[numthreads(16, 16, 1)]
void filmEmulate(uint3 tid : SV_DispatchThreadID,
                 uniform Texture2D<float4>   src,
                 uniform Texture2D<float4>   halo,
                 uniform Texture2D<float4>   lut,
                 uniform RWTexture2D<float4> dst,
                 uniform ConstantBuffer<FilmParams> p)
{
    if (tid.x >= p.size.x || tid.y >= p.size.y) return;

    const float4 here = src[tid.xy];
    float3 c = here.rgb;
    if (p.blurSigma >= 0.3f)
    {
        const float w1 = exp(-0.5f / (p.blurSigma * p.blurSigma));
        const int2 hi = int2(p.size) - 1;
        float3 sum = float3(0.0f, 0.0f, 0.0f);
        float total = 0.0f;
        for (int dy = -1; dy <= 1; ++dy)
            for (int dx = -1; dx <= 1; ++dx)
            {
                const float w = (dx == 0 ? 1.0f : w1) * (dy == 0 ? 1.0f : w1);
                sum += w * src[clamp(int2(tid.xy) + int2(dx, dy), int2(0, 0), hi)].rgb;
                total += w;
            }
        c = sum / total;
    }
    const float3 around = (p.haloSize.x > 0u) ? haloAt(halo, tid.xy, p.size, p.haloSize) : c;

    const float3 rows[3] = { p.m0.xyz, p.m1.xyz, p.m2.xyz };
    float d[3];
    for (int k = 0; k < 3; ++k)
    {
        const float e = dot(rows[k], c);
        const float b = dot(rows[k], around);
        const float lit = max((e + p.halo[k] * b) / (1.0f + p.halo[k]), 1e-6f);
        d[k] = lutAt(lut, p.kind == 2u ? 0 : k, log10(lit / 0.18f) + p.midLogH, p);
    }
    if (p.kind == 2u)
    {
        d[1] = d[0];
        d[2] = d[0];
    }
    else
    {
        const float mean = (d[0] + d[1] + d[2]) / 3.0f;
        for (int k = 0; k < 3; ++k) d[k] += p.interimage * (d[k] - mean);
    }

    float3 film;
    for (int k = 0; k < 3; ++k)
    {
        const float s = p.scan[p.kind == 2u ? 0 : k];
        if (p.kind == 1u)
        {
            const float up = max(d[k], 0.0f);
            film[k] = 0.18f * pow(10.0f, p.reversalContrast * d[k] + s * up * up);
        }
        else
        {
            film[k] = 0.18f * max(pow(10.0f, s + d[k]) - 1.0f, 0.0f) / (pow(10.0f, s) - 1.0f);
        }
    }

    dst[tid.xy] = float4(lerp(here.rgb, film, p.amount), here.a);
}
