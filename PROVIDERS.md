# Provider policy and capability matrix

## Non-negotiable policy

**FREE MODE is enforced.** This release contains no paid API adapter or paid-provider fallback. Do not paste a paid-service key into the app; no key form or backend request path exists. An optional free quota is not treated as permanently free or a production guarantee. This policy can change only through a deliberate code change and updated user-facing cost/terms warning—not by an automatic switch.

| Capability | Implemented provider | Cost class | Status / limits | Configuration |
|---|---|---|---|---|
| Story & script | Built-in Indonesian story scaffold | Local/free | Always ready; template-based first draft, lower creativity than an LLM | None |
| Story & script (optional) | Ollama local REST API | Local/free | Optional; model and model license selected/managed by user. If unavailable, explicit built-in fallback. No model auto-download. | `OLLAMA_BASE_URL`, `OLLAMA_MODEL` |
| Scene art | Pillow scene plate renderer | Local/free | Working CPU illustrations; procedural stylized drawings, not diffusion-generated images/reference sheets | Included |
| Advanced image gen | ComfyUI/Stable Diffusion/SDXL/FLUX | Local model runtime | **Unavailable in this build.** Separately install workflow, checkpoint and extensions; assess exact licenses, GPU and model terms | No adapter yet |
| Generative video | Wan / AnimateDiff | Local model runtime | **Unavailable in this build.** High compute/storage burden; no hosted free quota assumed | No adapter yet |
| Animation fallback | FFmpeg | Local/free | Working motion-comic camera motion; FFmpeg required; not character rigging or lip sync | Install FFmpeg and ensure `ffmpeg` is on PATH |
| Indonesian TTS | Piper | Local/free | Official catalog includes one inspected `id_ID-news_tts-medium` voice (single speaker, medium quality). Its card references dataset terms and a Lessac fine-tune; validate license and pronunciation. No built-in model download. | `PIPER_BIN`, `PIPER_MODEL` |
| Music | Procedural score | Local/free | Working original ambient tone bed; no samples or commercial music model | Included |
| Captions | Built-in SRT writer | Local/free | Working scene-bound Indonesian SRT; sentence-level timing is approximated by scene duration | Included |
| Export / QA | FFmpeg + optional FFprobe | Local/free | MP4 export if FFmpeg build has libx264; FFprobe details only when installed | Install FFmpeg/FFprobe |

## Adapter and connection semantics

The app's `/api/health` and Provider Settings page report installed/configured capability, not actual quality or remote service SLA. Ollama availability is based on its executable being installed or an explicit base URL. The story action makes a local request, validates JSON, and uses the built-in scaffold if the local call fails. No external network endpoint is configured by default. TTS only starts when both executable and model paths exist. The CLI is called directly; there is no voice-model auto-fetch.

## Research-only hosted options (not integrated)

- **Gemini Developer API:** limited free access to eligible models exists at research snapshot, while paid tiers and upgrade paths also exist. Quotas/eligibility can change. Use only through deliberate opt-in and an explicit cost ceiling in a future adapter. Official [pricing](https://ai.google.dev/gemini-api/docs/pricing), [terms](https://ai.google.dev/gemini-api/terms).
- **Hugging Face Inference Providers:** official [pricing documentation](https://huggingface.co/docs/inference-providers/pricing) currently lists no included inference credits for Free users; PRO users receive credits and paid overage exists. Not a zero-cost default.
- **Azure Speech:** official [voice-language list](https://learn.microsoft.com/en-us/azure/ai-services/speech-service/language-support?tabs=tts) includes Indonesian (`id-ID`), but this is a cloud service with its own billing/terms. Not integrated.
- **Edge TTS:** community wrapper, not an official stable perpetual-free product contract. Not integrated.

## Model/voice license checklist

Before using any downloaded model for a real production, record:

1. Exact repository/model revision and weight file.
2. Software license **and** weight license/model card (they can differ).
3. Commercial use, redistribution, attribution, acceptable use and output restrictions.
4. Dataset and voice/model card conditions; for Piper, check that exact voice's model card.
5. Checkpoint/LoRA/ControlNet/custom-node license for image generation.
6. Codec/FFmpeg build and patent implications for the delivery region/usage.
7. Re-check before shipping because upstream licenses and terms can change.

Never assume “open source”, “open weights”, “free download”, or “public demo” is equivalent to free commercial inference.
