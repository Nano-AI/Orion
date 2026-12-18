// Film halation, step 1 — subsample before the wide blur.
//
// research/film-emulation.md §4. Halation is light that crossed the emulsion,
// bounced off the back of the base and came back a fraction of a millimetre
// away: a blur several hundred microns wide. At full resolution that is a
// radius of tens of pixels, so — as the guided filter does (guide_down.slang,
// He & Sun 2015) — the blur runs on a grid `scale` times smaller, where the
// same width is a few pixels, and the film node lifts it back bilinearly.
//
// The guide's own downsample is two-channel; this one is the same box
// average over four.

struct FilmHaloDownParams
{
    uint2 outSize;
    uint2 inSize;
    int   scale;
    int   _pad[3];
};

[shader("compute")]
[numthreads(16, 16, 1)]
void filmHaloDown(uint3 tid : SV_DispatchThreadID,
                  uniform Texture2D<float4>   src,
                  uniform RWTexture2D<float4> dst,
                  uniform ConstantBuffer<FilmHaloDownParams> p)
{
    if (tid.x >= p.outSize.x || tid.y >= p.outSize.y) return;

    const int s = max(p.scale, 1);
    const int2 origin = int2(tid.xy) * s;
    float4 sum = float4(0.0f, 0.0f, 0.0f, 0.0f);
    float count = 0.0f;
    for (int dy = 0; dy < s; ++dy)
        for (int dx = 0; dx < s; ++dx)
        {
            const int2 q = origin + int2(dx, dy);
            if (q.x >= int(p.inSize.x) || q.y >= int(p.inSize.y)) continue;
            sum += src[q];
            count += 1.0f;
        }
    dst[tid.xy] = sum / max(count, 1.0f);
}
