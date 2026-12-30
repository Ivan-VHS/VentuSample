# Apple Digital Masters Readiness v1 — Reaper

**Статус:** executable readiness contract + conformance fixtures.  
**Owner:** VentuSample (аудиоизмерения и DSP) / Reaper (политика, проверка отчёта, CI).  
**Не является:** Apple Digital Masters certification, аудиокодером, полноценной mastering DAW или заменой прослушивания.

## Что реализовано

- Reaper-модуль `automation/reaper/apple_digital_masters_v1.rpr` проверяет форму отчёта, формат и bit depth, частоту дискретизации, lossless-исходник, безопасное имя, обязательные поля метаданных, политику SRC и dithering.
- Локальный профиль Ventu блокирует true peak выше **−1.0 dBTP**. Это консервативное правило Ventu, а не заявление о числовом обязательстве Apple.
- Диапазон **−16…−14 LUFS** отображается как рекомендация. LUFS вне диапазона или отсутствие измерения не блокирует доставку и не вызывает автоматическую нормализацию.
- Проверки mono, низкочастотной ширины, спектра, reference A/B, уровней, систем прослушивания, gapless и human approval представлены как подтверждаемые evidence-флаги. Reaper не изображает, будто сам прослушал или измерил то, для чего нет аудиоданных.
- AAC round-trip и Apple-device listening отделены от локального DSP. Отдельно фиксируются наличие adaptive master и approval студии.
- Результат всегда возвращает `apple_adm_certified: false`. Последний статус — только готовность к внешней процедуре, а не присвоение Apple Digital Masters badge.

## Apple delivery facts versus Ventu policy

Apple Digital Masters delivery guide specifies 24-bit assets and approved sample rates: 44.1, 48, 88.2, 96, 176.4 and 192 kHz. Use the native/high-resolution source; do not manufacture quality by upsampling. Apple also recommends auditioning the encoded result using the current Apple AAC encoder. The ADM programme has a separate studio approval / delivery process. See the official [Apple Digital Masters page](https://www.apple.com/apple-music/apple-digital-masters/), [Apple Video and Audio Asset Guide](https://help.apple.com/itc/videoaudioassetguide/en.lproj/static.html), and [Apple Music Provider Support](https://itunespartner.apple.com/music/support).

Ventu's −1 dBTP ceiling and −16…−14 LUFS range are local defaults for a conservative streaming-oriented workflow. Apple Sound Check / loudness normalization is not a single mandatory LUFS number that this validator can certify. Do not describe a passing local report as Apple approval.

## Input contract

The evaluator accepts a map with schema `ventusample.apple-digital-masters-readiness.v1`. The minimum release fields include:

- `file_stem`: basename without extension, e.g. `Artist_Title_Master`; no path, spaces or unsafe punctuation.
- `container`: `wav` or `aiff`; `delivery_codec` must be `pcm` (a WAV/AIFF extension does not make a lossy payload lossless).
- `source_bit_depth`, `delivery_bit_depth`: integer depth; delivery must be 24–32 and cannot exceed source depth.
- `source_sample_rate`, `sample_rate`: source and delivery rates. Delivery must be in the Apple-supported list, must not exceed the source rate, and any downsample must declare `production_sinc`.
- `source_codec`: `pcm`, `flac` or `alac`; lossy MP3/AAC inputs are rejected.
- `true_peak_measured`, `true_peak_dbtp`: measured value from Ventu's mastering report. Reaper validates the supplied number; the C++ DSP engine owns the audio measurement.
- `dither_applied`, `dither_type`, `noise_shaping`: no dither at unchanged bit depth; TPDF when reducing depth; no noise shaping for 24-bit output.
- `metadata`: non-empty `isrc`, `upc`, `composer`, `producer`. This checks presence only; distributor-side identity/check-digit validation remains external.

Optional measured `integrated_lufs` and `phase_correlation` are bounded and interpreted as measurements, not proof that all mixing advice is satisfied.

## 77-point checklist crosswalk

Status key: **Gate** = machine-enforced by the Reaper report contract; **Evidence** = must be measured or confirmed by a human/adapter; **Advice** = recommendation, not a release blocker; **External** = needs a codec, device, distributor or Apple process; **Not in DSP** = no corresponding processor in the current Ventu mastering chain.

| # | Topic | Implementation status |
|---:|---|---|
| 1 | WAV/AIFF delivery, 24-bit minimum | Gate: container and 24–32-bit depth |
| 2 | Supported sample rate | Gate: exact six-rate allow-list |
| 3 | No MP3/AAC mastering source | Gate: lossy source codec rejected |
| 4 | True peak ceiling | Gate: Ventu −1 dBTP policy; not an Apple certification number |
| 5 | −14…−16 LUFS | Advice: measured integrated LUFS; out-of-band is non-blocking |
| 6 | 1–2 dB headroom before limiter | Evidence: gain staging review; no claim of automatic headroom measurement |
| 7 | Avoid excessive limiting | Evidence: audition/GR review; limiter reports gain reduction |
| 8 | Mono compatibility | Evidence: explicit checked + compatible flags |
| 9 | Quality SRC | Gate: downsample requires Ventu production sinc path; upsampling rejected |
| 10 | Dither only on bit-depth reduction | Gate: dither policy |
| 11 | No noise shaping on 24-bit | Gate: dither policy |
| 12 | Artist_Title_Version filename | Gate: safe stem with at least three underscore-separated parts |
| 13 | ISRC, UPC, composer, producer | Gate: non-empty fields; distributor validates identity/check digits |
| 14 | Gapless playback | Evidence: explicit gapless listening flag |
| 15 | ADM technical/studio procedure | External: local report never claims certification |
| 16 | HPF on non-bass | Advice: mix decision; not auto-applied to every stem |
| 17 | LPF / air control | Advice: no universal 16–18 kHz ceiling |
| 18 | Kick/bass sidechain | Not in DSP: no sidechain compressor in this mastering slice |
| 19 | Mid/side width | Not in DSP: no general M/S processor |
| 20 | Reference A/B cadence | Evidence: reference A/B confirmation |
| 21 | Quiet/medium/loud playback | Evidence: listening-level confirmation |
| 22 | Headphones/monitors/phone/car | Evidence: system check confirmation |
| 23 | Dynamic EQ | Not in DSP: no dynamic EQ implementation |
| 24 | Parallel compression | Not in DSP: no parallel compressor implementation |
| 25 | Vocal/build automation | Evidence: arrange/mix workflow, outside final-master gate |
| 26 | De-esser | Not in DSP: no de-esser implementation |
| 27 | Multiband compression | Not in DSP: no multiband compressor implementation |
| 28 | Mono low end below 120 Hz | Evidence: low-end mono check |
| 29 | Reverb sends | Advice: mix routing decision, not a mastering validator |
| 30 | Print separate stems | Evidence: delivery manifest/stem export workflow |
| 31 | Sub-bass 20–60 Hz | Advice: spectrum/audition decision |
| 32 | Bass 60–250 Hz | Advice: tonal balance decision |
| 33 | Low-mids 250–500 Hz | Advice: inspect masking/mud |
| 34 | Mids 500 Hz–2 kHz | Advice: vocal intelligibility review |
| 35 | Upper-mids 2–5 kHz | Advice: harshness review |
| 36 | Presence 5–8 kHz | Advice: clarity review |
| 37 | Air 8–12 kHz | Advice: tonal balance review |
| 38 | Brilliance 12–20 kHz | Advice: restrained high-frequency review |
| 39 | Spectrum analyzer | Evidence: spectral-balance check; Reaper accepts evidence, it does not invent a spectrum |
| 40 | Resonance notches | Advice: corrective EQ decision |
| 41 | Broad/narrow Q | Advice: EQ design decision |
| 42 | Linear/minimum phase EQ | Not in DSP: no mastering EQ phase-mode selector |
| 43 | Tilt EQ | Not in DSP: no tilt-EQ processor |
| 44 | Dynamic EQ on vocal/snare | Not in DSP: no dynamic EQ processor |
| 45 | Frequency masking | Evidence: mix review, not inferred from LUFS |
| 46 | Compressor ratios | Not in DSP: no general compressor chain |
| 47 | Attack time | Not in DSP: no general compressor attack control |
| 48 | Tempo-synced release | Not in DSP: no tempo-aware compressor |
| 49 | Soft knee | Not in DSP: no compressor knee control |
| 50 | Limiter look-ahead | Implemented in Ventu offline linked limiter; bounded look-ahead |
| 51 | Serial compression | Not in DSP: no serial compressor stages |
| 52 | Drum bus compression | Not in DSP: no dedicated drum-bus compressor |
| 53 | Multi-stage vocal compression | Not in DSP: no vocal compressor stages |
| 54 | OTT restraint | Not in DSP: no OTT processor |
| 55 | Gain staging | Evidence: levels review; processor-input metering is not inferred here |
| 56 | RMS versus peak | Measured in Ventu render reports; distinct fields |
| 57 | Crest factor | Available in sample-quality/pack evidence; review remains contextual |
| 58 | True-peak meter | Implemented as Ventu windowed-sinc estimate; not represented as Apple certification |
| 59 | Haas widening | Not in DSP: no Haas widener |
| 60 | Mid/side EQ | Not in DSP: no general M/S EQ |
| 61 | Stereo imager / mono low end | Evidence: low-end mono review; no general imager claimed |
| 62 | Reverb pre-delay | Not in DSP: no reverb design controls in this mastering pass |
| 63 | Early reflections/tail | Not in DSP: no mastering reverb processor |
| 64 | Vocal delay throws | Evidence: mix/arrangement workflow |
| 65 | Panning law | Not in ADM release gate; DAW mixing configuration |
| 66 | LCR panning | Evidence: mix review |
| 67 | Binaural panning | Not in DSP: no binaural renderer |
| 68 | Stereo correlation | Ventu has stereo analysis; no fixed 0.3–0.7 pass band is imposed |
| 69 | EQ → compression → saturation → limiting | Partial: DC/HPF → optional ADAA saturation → linked limiter; EQ/compression stages not claimed |
| 70 | Linear-phase EQ first | Not in DSP: no linear-phase mastering EQ |
| 71 | Gentle glue compression | Not in DSP: no general glue compressor |
| 72 | Tape/tube saturation | Partial: ADAA soft saturation; not tape/tube emulation |
| 73 | Exciter | Not in DSP: no dedicated exciter |
| 74 | True-peak limiter | Implemented offline; default Ventu delivery ceiling −1 dBTP |
| 75 | TPDF dither for 16-bit | Policy implemented for down-conversion; 16-bit is not accepted by this 24-bit ADM profile |
| 76 | Spectrogram/phase/loudness final check | Partial: LUFS/true peak/phase evidence; spectrogram and final human review remain separate |
| 77 | Private AAC/streaming export test | External: Apple AAC round-trip and device audition are evidence flags, not simulated locally |

## Current Ventu DSP boundary

The real mastering pass contains optional DC removal, a second-order high-pass, optional first-order ADAA saturation, a stereo-linked look-ahead limiter and final true-peak safety trim. Ventu already has gated integrated loudness analysis and a high-quality offline sinc resampler. It does **not** currently expose a full mastering EQ, general compressor, multiband/dynamic EQ, de-esser, exciter, M/S processor, or Apple AAC encoder inside this slice. The Reaper contract deliberately does not pretend those processors exist.

## Verification

With Reaper checked out at the pin in `.github/workflows/apple-digital-masters-readiness.yml`:

```sh
python -m reaper --check automation/reaper/apple_digital_masters_v1.rpr
python -m reaper --check tests/reaper/apple_digital_masters_v1_conformance.rpr
python -m reaper tests/reaper/apple_digital_masters_v1_conformance.rpr
```

Expected terminal marker: `VENTUSAMPLE_APPLE_DIGITAL_MASTERS_V1:PASS`.

The C++ mastering API has a separate `ventusample-mastering` CTest. A successful Reaper policy test is not evidence that audio was rendered, AAC encoded, auditioned, or Apple-approved.
