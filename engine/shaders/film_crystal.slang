// Crystal grain: each emulsion layer rendered grain by grain.
//
// research/film-grain-crystal.md. A layer is a Boolean model (Newson, Delon
// and Galerne, CGF 36(8), 2017, §2-4): discs of log-normal radius at the
// points of a Poisson process whose intensity is the layer's net density
// times ln 10 over the mean disc area (Nutting's law). The plane is cut into
// cells; a cell's grains come from a hash of its coordinates, so nothing is
// stored and any tile renders the same grains. A pixel is the scan's aperture:
// its transmittance is the share of an s x s grid of points no disc covers,
// rasterised into a bit mask in threadgroup memory. FilmGrain.cpp works out
// every number this reads.
//
// Out: per layer, the pixel's transmittance over base, which the film node
// scans through the scanner's Gaussian in place of its own density.

/// ⚠ Mirrors `film::CrystalParams` in FilmGrain.h.
struct FilmCrystalParams
{
    uint2  size;
    uint2  origin;
    uint2  extent;
    uint   layers;
    uint   seed;
    float4 lambda;
    float4 radius;
    float4 cap;
    float4 gamma;
    float4 floor;
    uint4  cells;
    uint4  sub;
    float  spread;
    float  sign;
    float2 pad;
};

/// Jarzynski and Olano, "Hash Functions for GPU Rendering", JCGT 9(3), 2020.
uint4 pcg4d(uint4 v)
{
    v = v * 1664525u + 1013904223u;
    v.x += v.y * v.w; v.y += v.z * v.x; v.z += v.x * v.y; v.w += v.y * v.z;
    v ^= v >> 16u;
    v.x += v.y * v.w; v.y += v.z * v.x; v.z += v.x * v.y; v.w += v.y * v.z;
    return v;
}

float unit(uint h) { return float(h >> 8u) * (1.0f / 16777216.0f); }

/// Knuth's sequential inversion: a Poisson count from one uniform, given
/// exp(-mean). ponytail: a mean over ~60 underflows; cells hold a few grains.
uint poisson(float mu, float p0, float u)
{
    float p = p0;
    float f = p;
    uint n = 0u;
    while (u > f && n < 255u)
    {
        n += 1u;
        p *= mu / float(n);
        f += p;
    }
    return n;
}

/// One bit per point of a 32 x 32 block of a pixel's grid, for each of the
/// group's 256 threads: threadgroup memory (32 KB), which a thread's own
/// array is not, and four times faster for it.
groupshared uint gBits[256 * 32];

/// Points of the pixel's s x s grid, in its 32 x 32 block `block`, that no
/// grain of layer k covers. `mu`, `p0`: the mean grain count of a cell in each
/// of the 3 x 3 pixels round `at`, and exp(-mean). `slot`: this thread's 32
/// words of gBits, one a row.
uint uncovered(int2 at, int2 block, int k, float mu[9], float p0[9], uint slot, FilmCrystalParams p)
{
    const float m = float(p.cells[k]);
    const float s = float(p.sub[k]);
    const float r0 = p.radius[k], cap = p.cap[k];
    const float2 lo = float2(at) + float2(block) * (32.0f / s);
    const float2 hi = lo + 32.0f / s;
    const int2 c0 = int2(floor((lo - cap) * m));
    const int2 c1 = int2(floor((hi + cap) * m));
    for (uint w = 0u; w < 32u; ++w) gBits[slot + w] = 0u;
    for (int cy = c0.y; cy <= c1.y; ++cy)
        for (int cx = c0.x; cx <= c1.x; ++cx)
        {
            const int2 q = clamp(int2(floor(float2(cx, cy) / m)) - at + int2(1, 1), int2(0, 0), int2(2, 2));
            const int j = q.y * 3 + q.x;
            if (mu[j] <= 0.0f) continue;
            const uint4 cellKey = uint4(uint(cx), uint(cy), uint(k), p.seed);
            const uint n = poisson(mu[j], p0[j], unit(pcg4d(cellKey).x));
            for (uint g = 0u; g < n; ++g)
            {
                const uint4 h = pcg4d(cellKey + uint4(0u, 0u, (g + 1u) << 2u, 0u));
                const float2 centre = (float2(cx, cy) + float2(unit(h.x), unit(h.y))) / m;
                if (any(centre < lo - cap) || any(centre > hi + cap)) continue;
                // Log-normal radius: an Irwin-Hall deviate (four bytes, unit
                // variance), clamped at 3 sigma as FilmGrain.cpp's area assumes.
                const uint b = h.z;
                const float z = (float((b & 255u) + ((b >> 8u) & 255u) + ((b >> 16u) & 255u) + (b >> 24u)) - 510.0f) *
                                (1.0f / 147.8005f);
                const float r = min(r0 * exp(p.spread * clamp(z, -3.0f, 3.0f)), cap) * s;
                // The grain's rows of points, each a run of bits: point i's
                // centre is at i + 0.5, so c is the grain in point units.
                const float2 c = (centre - lo) * s - 0.5f;
                const int j0 = max(int(ceil(c.y - r)), 0), j1 = min(int(floor(c.y + r)), 31);
                for (int row = j0; row <= j1; ++row)
                {
                    const float dy = float(row) - c.y;
                    const float half = sqrt(max(r * r - dy * dy, 0.0f));
                    // Strictly inside: i in (c.x - half, c.x + half).
                    const int i0 = max(int(floor(c.x - half)) + 1, 0);
                    const int i1 = min(int(ceil(c.x + half)) - 1, 31);
                    // Bits i0..i1; at i1 = 31 the shift wraps to 0, and so does the sum.
                    if (i0 <= i1) gBits[slot + uint(row)] |= (2u << uint(i1)) - (1u << uint(i0));
                }
            }
        }
    uint covered = 0u;
    for (uint w = 0u; w < 32u; ++w) covered += countbits(gBits[slot + w]);
    return 1024u - covered;
}

[shader("compute")]
[numthreads(16, 16, 1)]
void filmCrystal(uint3 tid : SV_DispatchThreadID,
                 uint gi : SV_GroupIndex,
                 uniform Texture2D<float4>   density,
                 uniform RWTexture2D<float4> plate,
                 uniform ConstantBuffer<FilmCrystalParams> p)
{
    if (tid.x >= p.extent.x || tid.y >= p.extent.y) return;
    const int2 at = int2(p.origin + tid.xy);
    if (at.x >= int(p.size.x) || at.y >= int(p.size.y)) return;

    float3 net[9];
    for (int j = 0; j < 9; ++j)
    {
        const int2 q = clamp(at + int2(j % 3 - 1, j / 3 - 1), int2(0, 0), int2(p.size) - 1);
        const float3 d = density[q].rgb;
        for (int k = 0; k < 3; ++k) net[j][k] = p.gamma[k] * max(p.sign * d[k] + p.floor[k], 0.0f);
    }

    float4 out = float4(0.0f, 0.0f, 0.0f, 0.0f);
    for (int k = 0; k < int(p.layers); ++k)
    {
        float mu[9], p0[9];
        for (int j = 0; j < 9; ++j)
        {
            mu[j] = min(p.lambda[k] * net[j][k], 60.0f);
            p0[j] = exp(-mu[j]);
        }
        const int blocks = int(p.sub[k] / 32u);
        uint open = 0u;
        for (int by = 0; by < blocks; ++by)
            for (int bx = 0; bx < blocks; ++bx) open += uncovered(at, int2(bx, by), k, mu, p0, gi * 32u, p);
        // Transmittance never reads as zero: half a point, the grid's limit.
        out[k] = max(float(open), 0.5f) / float(p.sub[k] * p.sub[k]);
    }
    if (p.layers == 1u) out = float4(out.x, out.x, out.x, 0.0f);
    plate[at] = out;
}
