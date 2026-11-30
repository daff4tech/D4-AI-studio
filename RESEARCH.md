# Technology research — DF4TECH AI Animation Studio

**Research snapshot:** 30 November 2026 (UTC). These are point-in-time observations, not a guarantee that third-party terms, model cards, prices, service availability, quotas, or voice licenses remain unchanged. Re-check upstream terms before each deployment/use, especially for commercial distribution. Output-quality ranks are qualitative engineering judgments, not a controlled benchmark.

## Findings in brief

The literal constraint “free forever, zero mandatory paid API” rules out any hosted inference service as the core. Use local inference where the user has compatible equipment; keep a capable CPU-friendly, deterministic media path that does not need any model download. A model being open-weight or its repository being open-source does **not** make inference compute free, make every model/voice license permissive, or promise the model fits consumer hardware.

The implemented baseline deliberately selects **FastAPI + SQLite-free JSON checkpoints + Ollama as an optional local story provider + Pillow-generated 2D illustrated plates + FFmpeg camera-motion rendering (via system binary or the optional-platform `imageio-ffmpeg` wheel) + original procedural ambient audio + SRT**. Piper narration is an optional local executable/model integration. Cloud text/image/video APIs, ComfyUI workflows, diffusion image generation, and full generative video are researched but not silently invoked by this build. This is an honest quality/scope boundary: the current baseline produces a stylized motion-comic, not diffusion-generated character animation.

## Comparison and ranking

Score direction: 1 = low, 5 = high. “Cost” score is best if it can be used without an ongoing provider charge (hardware/electricity still count). Quality is expected suitability for this workflow, not a benchmark score. Hardware is the compute actually needed by the selected implementation or an optional route.

| Rank / candidate | Category / quality | Cost & free limit | Integration / reliability | Indonesian support | License / commercial caveat | Hardware | Decision |
|---|---|---|---|---|---|---|---|
| 1. Local Ollama + Qwen instruct model | Text, story; high potential with a good instruct model | No per-token bill locally; model download and compute are the user's cost | Simple local REST API; local availability depends on installation | Multilingual models generally support Indonesian; test the exact model/version and script quality | Ollama engine is MIT; each model has its **own** terms. Qwen model families/sizes do not all share one license. Review the exact card | Small quantized models may run on CPU/RAM; quality/speed improve with GPU/RAM. Model sizes vary widely | Optional local story provider; no outbound provider fallback |
| 2. Built-in story scaffold + scene templates | Text/story; adequate editable first draft, lower creative variance | No API or model fee; no usage cap | Always available, deterministic and testable | Written directly in Indonesian; heuristics are not a native-speaker quality guarantee | Project code license is MIT; generated text is user-editable | Any modest computer | Baseline to preserve offline function; it is not mislabeled as LLM generation |
| 3. Built-in Pillow art + FFmpeg camera motion | Visuals/animation; stylized motion-comic, not generative art | No API charge. Disk, CPU time, electricity and installed binaries | Reproducible local pipeline; FFmpeg availability varies by OS install | Text/captions use supplied Indonesian content | Pillow HPND; FFmpeg build license varies with enabled codecs; output codec patents are a separate issue | CPU works; 720p recommended for modest hardware; 1080p slower/larger | Baseline art and actual pan/zoom animation |
| 4. Piper (active OHF project) | Offline TTS; quality depends on voice/model | Engine is local/free; no API quota; installation/model storage required | Local CLI; straightforward only after model and executable are provided | Verify a supported `id_ID` voice and inspect its MODEL_CARD; existence/support does not establish an acceptable voice license | Current OHF repository is GPL-3.0; voice models have separate terms; archived Rhasspy Piper was MIT and is no longer the maintained project | CPU, normally practical on modest hardware | Optional voice adapter; disabled unless both executable and model are explicitly configured |
| 5. ComfyUI + compatible local SD/SDXL checkpoint | Image/character/environment; potentially high, prompting and consistency tuning needed | Software/model files can be downloaded without an inference invoice; local electricity/storage apply | Node-graph backend/API; workflows, custom nodes and model downloads increase maintenance | Prompt adherence can be weaker for Indonesian; translate prompt concepts carefully | ComfyUI code GPL-3.0; each checkpoint/LoRA/adapter separately licensed. SD v1 uses OpenRAIL-M with use restrictions; never assume an arbitrary SDXL/FLUX checkpoint has identical terms | Diffusion is GPU/VRAM intensive; low-memory optimizations do not imply acceptable speed | Future optional local image adapter; not bundled |
| 6. Wan2.1 local | Generative image-to-video / text-to-video; impressive research output but variable consistency and cost in time | Weights/software can be run without hosted fees; compute, storage, electricity are not free | Research repository and evolving local integrations; substantially more operationally demanding than FFmpeg | No Indonesian-language video quality claim; translate and validate prompts | Official repository states Apache-2.0 for repository. Review model cards/weights and dataset notices independently | GPU strongly recommended; model variants differ materially; do not promise CPU/modest-PC throughput | Optional advanced mode only; not part of baseline acceptance path |
| 7. AnimateDiff | Diffusion-based animation; can add motion to supported image-generation checkpoints | Local compute, no hosted invoice | Official implementation is from 2024 and expects compatible diffusion stack/checkpoints | No Indonesian-specific guarantee | Official implementation Apache-2.0; base checkpoints and motion assets retain their own licenses | GPU and model storage; quality/memory dependent on base model | Research reference; model license and stale dependencies require review |
| 8. Gemini Developer API free tier | Hosted text/multimodal; high quality when model access and quotas permit | Free tier is limited to certain models; quotas change. Paid tier exists. Free plan documentation says submitted content may be used to improve products; paid tier differs. No perpetual quota guarantee | Very easy API, but account, key, changing model availability and limits are dependencies | Strong multilingual capability is plausible; validate Indonesian outputs for chosen model | Provider terms and model-specific terms apply; not an OSS local engine | No local GPU, but network/account needed | Not integrated; never an automatic fallback. Optional API only if users explicitly opt into a separately-reviewed free tier |
| 9. Hugging Face Inference Providers | Hosted models across modalities; quality varies by provider/model | Current official billing page says free users have no included Inference Provider compute credits; PRO includes credits, paid use is available. Do not call this permanently free | Broad catalogue, but routing/provider availability and billing state vary | Depends on exact model | Underlying model/provider licenses differ | No local GPU but Internet/account | Not considered a core free option; no integration |
| 10. Edge TTS / Azure Speech | Indonesian hosted voices are documented by Azure Speech; Edge TTS wrapper may use an unofficial service | Edge wrapper has no predictable quota/SLA/official API guarantee; Azure Speech is a metered product with applicable pricing | Unofficial wrapper may break and its use is subject to Microsoft terms; official Azure requires credentials and billing setup | Official Azure language list includes id-ID voices; that is not evidence an unofficial wrapper is a stable/free commercial API | The official voice service's terms differ from open source; review service terms. Edge TTS is not treated as licensed free service | Network only | Not used. Do not promise free or commercial use of a wrapper |

### Relative trade-off matrix (1–5)

| Candidate | Output quality | Zero recurring provider cost | Ease | Reliability for offline use | Indonesian | License confidence |
|---|---:|---:|---:|---:|---:|---:|
| Ollama + exact local instruct model | 4 | 5 | 3 | 4 | 4* | 3* |
| Built-in story scaffold | 2 | 5 | 5 | 5 | 5 | 5 |
| Local Pillow/FFmpeg | 2 | 5 | 4 | 4 | 5** | 4* |
| Piper (specific licensed id_ID voice) | 3 | 5 | 3 | 4 | 4* | 2* |
| ComfyUI + checked checkpoint | 4 | 5 | 2 | 3 | 2 | 2* |
| Wan/AnimateDiff local | 4 | 5 | 1 | 2 | 2 | 3* |
| Gemini free tier | 4 | 2 | 4 | 1 | 4 | 2 |
| HF Inference Providers | 3 | 1 | 4 | 1 | 3 | 2 |
| Edge TTS wrapper | 3 | 1 | 3 | 1 | 4 | 1 |

`*` depends on exact model, voice, build, dataset and current terms; validate individually. `**` supplied Indonesian text is preserved; image pipeline itself is mostly graphical rather than semantic text generation.

## Category notes / validation trail

### A. Indonesian story generation

- **Ollama** exposes a local REST API and documents structured-format output, model management and local inference. API endpoint and request shape must be taken from Ollama's official docs, not invented by an app. Project license: MIT. Official sources: [Ollama repository](https://github.com/ollama/ollama), [API docs](https://github.com/ollama/ollama/blob/main/docs/api.md), [structured outputs](https://ollama.com/blog/structured-outputs).
- **Qwen** is one candidate model family, not a blanket license. Inspect the exact Hugging Face model card/license selected by the user; parameter count/quantization controls both quality and memory. The app defaults only to `qwen3:4b` if Ollama is installed and responds; model pull is not performed automatically. Official model catalogue: [Qwen on Hugging Face](https://huggingface.co/Qwen), [Ollama model library](https://ollama.com/library).
- **Gemini API**: official pricing documentation displays limited free access to certain models and paid tiers. A key/free tier does not make the product permanently free; quotas, eligible models, content handling and paid upgrade options change. Sources: [official pricing](https://ai.google.dev/gemini-api/docs/pricing), [API docs](https://ai.google.dev/gemini-api/docs).
- **Hugging Face**: official pricing page currently says Free users receive no included monthly inference-provider credits; usage can be pay-as-you-go or credits. Source: [Inference Providers pricing](https://huggingface.co/docs/inference-providers/pricing).
- Llama-family model weights often have community/custom licenses rather than one OSI-approved license; check each exact card, not just the runtime.

### B. Image generation and consistency

- **ComfyUI** is a GPL-3.0 node-based local inference application with broad workflows and model integrations. Source code license covers ComfyUI, not the model weights, extensions, LoRAs or resulting style rights: [official repository](https://github.com/Comfy-Org/ComfyUI), [documentation](https://docs.comfy.org/).
- **Stable Diffusion v1** repository describes CreativeML OpenRAIL-M with use-based restrictions and points to model weights/cards. The repository text does not grant rights over all community checkpoints. Source: [CompVis repository](https://github.com/CompVis/stable-diffusion).
- **SDXL**: verify current base model card and usage terms before adopting: [official Stability AI model card](https://huggingface.co/stabilityai/stable-diffusion-xl-base-1.0).
- **FLUX**: model variants have materially different license terms (some open-weight non-commercial/research restrictions; some Apache variants). Do not claim “FLUX is open source/free for commercial use” without checking exact file/card. [Black Forest Labs models](https://huggingface.co/black-forest-labs).
- Character identity via text prompting alone is not reliable. Reference images, IP-Adapter/ControlNet/LoRA workflows and human approval help, but model and dataset rights must be checked; no guarantee of perfectly consistent identity.

### C. Video / animation

- **Wan2.1** upstream source contains model/runtime code, examples, tests, install instructions and a stated Apache-2.0 license; its repository history is active through 2025 and model inference still has heavy compute requirements. Verify exact variant/model card and current hardware docs. Sources: [GitHub](https://github.com/Wan-Video/Wan2.1), [license](https://github.com/Wan-Video/Wan2.1/blob/main/LICENSE.txt), [installation](https://github.com/Wan-Video/Wan2.1/blob/main/INSTALL.md).
- **AnimateDiff** official repo describes a plug-in motion module for text-to-image models; source tree includes requirements, scripts, configs and a license. Its default branch README indicates SD v1.5 and identifies an SDXL branch. It is research code; base checkpoint rights and older dependency compatibility are separate. Sources: [repository](https://github.com/guoyww/AnimateDiff), [paper](https://arxiv.org/abs/2307.04725), [requirements](https://github.com/guoyww/AnimateDiff/blob/main/requirements.txt).
- **Stable Video Diffusion** is an image-to-video research model rather than a general free hosted API; read its model card/license and hardware notes before use: [Stability AI SVD XT](https://huggingface.co/stabilityai/stable-video-diffusion-img2vid-xt).
- **2D motion fallback** here uses distinct scene artwork, time-varying zoom/pan camera movement, layered composition, timed scene clips and FFmpeg joining. This is real camera animation but not articulated character motion or lip sync. It is explicitly labeled motion-comic rather than advertised as generative video.

### D. Indonesian speech

- **Piper** current active upstream is [OHF-Voice/piper1-gpl](https://github.com/OHF-Voice/piper1-gpl), not the archived Rhasspy repo. Its official voice list explicitly includes Indonesian (`id_ID`). The inspected `id_ID-news_tts-medium` entry is a single-speaker medium-quality voice (63 MB weights) whose card points to an external dataset URL/license and says it was fine-tuned from the US English Lessac voice; those provenance terms require review and the card does not establish multiple distinct male/female voices. Check its [voice folder](https://huggingface.co/rhasspy/piper-voices/tree/main/id/id_ID/news_tts/medium), [model card](https://huggingface.co/rhasspy/piper-voices/blob/main/id/id_ID/news_tts/medium/MODEL_CARD), official [voice list](https://github.com/OHF-Voice/piper1-gpl/blob/main/docs/VOICES.md), GPL-3.0 engine terms and every selected voice card. Voice model availability is not a commercial rights grant.
- **Edge TTS** is a community wrapper around a Microsoft speech service, not an official durable free commercial API; its availability/terms can change. Official Azure lists Indonesian locale/voices, but Azure speech is a cloud product with its own terms and pricing. [edge-tts repository](https://github.com/rany2/edge-tts), [Azure supported language/voice list](https://learn.microsoft.com/en-us/azure/ai-services/speech-service/language-support?tabs=tts), [Azure pricing](https://azure.microsoft.com/pricing/details/cognitive-services/speech-services/).
- The build does not synthesize fictional voices if Piper is absent. It can render an ambient track and subtitles and clearly says narration is unavailable. It does not secretly substitute a paid cloud voice.

### E. Music / sound

- The baseline produces a deterministic, newly synthesized ambient tone bed in WAV. It is not sourced from an audio sample library. It is intentionally modest; it is not a generative music model or full sound-effects library.
- **MusicGen / AudioCraft** is a possible local research path, but inspect the code license and exact model-weight license/use restrictions independently. It can be computationally heavy and can raise training-data/rights considerations. [Meta AudioCraft repository](https://github.com/facebookresearch/audiocraft), [model cards](https://huggingface.co/facebook).
- Freesound/CC0 libraries can be used only with asset-level license/attribution checks; there is no third-party audio download integration here.

### F. Render / edit

- **FFmpeg** is a mature media toolkit; its build can be LGPL or GPL depending on build configuration and codecs. H.264 patent considerations are separate from copyright license. This app first uses system FFmpeg, then the `imageio-ffmpeg` Python wheel as a portability fallback. The inspected x86_64 wheel (imageio-ffmpeg 0.8.2) bundled FFmpeg 9.0.2 built with `--enable-gpl --enable-version3 --enable-libx264`; treat that executable as GPL-3.0-or-later and review its notices/source before redistribution. The Python wrapper is BSD-2-Clause, which does not relicense the bundled binary. The app source does not vendor that binary into Git; installing requirements fetches the separately licensed wheel. [FFmpeg license](https://ffmpeg.org/legal.html), [imageio-ffmpeg repository](https://github.com/imageio/imageio-ffmpeg), [wheel metadata/build recipe](https://github.com/imageio/imageio-ffmpeg/blob/master/setup.py), [documentation](https://ffmpeg.org/documentation.html).
- **Pillow** is used to generate artwork plates; [Pillow license](https://github.com/python-pillow/Pillow/blob/main/LICENSE).
- **MoviePy** is MIT and Python-friendly, but system FFmpeg is still required and runtime/memory costs remain. Not selected as the main renderer: [MoviePy documentation](https://zulko.github.io/moviepy/).
- **Remotion** is not selected; its license is not a universal permissive open-source license and may impose business-size terms. **Blender** can be an optional future integration for rigged character animation, but it adds installation and authoring complexity. [Blender](https://www.blender.org/about/license/).

## What was inspected / what was not

Inspected upstream project entry points, source-tree/README summaries, license pages, official API/pricing or voice docs for Ollama, ComfyUI, AnimateDiff, Wan2.1, Piper, FFmpeg/MoviePy, Google Gemini, Hugging Face inference, Microsoft voice support and Stable Diffusion. This research did **not** clone third-party systems into this repository and did **not** independently run benchmark models. No third-party hosted API was called by the application.

## Actual costs

| Route | Mandatory hosted payment | Other real cost |
|---|---|---|
| Built-in story scaffold + Pillow + FFmpeg | None | Computer, electricity, disk, and installing FFmpeg |
| Ollama + local model | None per generation | Model download/storage, RAM/GPU, electricity, model terms |
| Piper local TTS | None per synthesis | Voice model download/storage, CPU, voice-license review |
| ComfyUI / Wan / AnimateDiff | No inference invoice for local execution | Large downloads, GPU/VRAM/RAM, setup, electricity, time; licenses vary |
| Gemini free tier | No charge only within then-current eligible quota | Account/key, rate/eligibility changes, data terms, paid upgrade path; not relied on |
| HF Inference Providers | Not reliably zero-cost for free accounts according to current pricing | Credits/subscription or provider billing, account/key and changing routing |
| Azure Speech / other paid cloud | Paid unless current free allowance applies | Billing account, quota and overage risk; blocked from this build |

**No monthly savings estimate is meaningful without local hardware, output duration/resolution and usage frequency.** This software makes no cost or throughput guarantee for user-provided AI model installations.
