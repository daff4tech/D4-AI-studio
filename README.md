# DF4TECH AI Animation Studio

A local-first, free-mode Indonesian animation production workspace. A single project holds structured story + character notes, storyboard scenes, artwork, camera-motion render, original ambient audio, subtitles and QA checkpoints. The baseline runs without paid API keys or GPU inference.

> **Scope and truthfulness:** This first working build is a production workspace plus an efficient motion-comic pipeline, not a full generative-video studio. It makes procedural illustrated scene plates and animates the camera with FFmpeg. Optional Ollama can write a richer story; optional Piper can speak if you supply an Indonesian voice model. Diffusion artwork, Wan/AnimateDiff video, lip-sync, acting/rigs and per-character voice tracks are not connected. Missing optional features are reported unavailable rather than simulated.

## Quick start

**Run in Google Colab:** [Open the one-click notebook](https://colab.research.google.com/github/daff4tech/D4-AI-studio/blob/arena/6b2e85bc-d4-ai-studio/notebooks/DF4TECH_AI_Animation_Studio_Colab.ipynb). It clones this branch, installs dependencies, mounts Drive for persistent project assets, and exposes the UI inside the notebook. Google Colab availability/runtime limits are separate from the app; the notebook does not request a paid GPU or API key.

Local requirements: Python 3.10+. `imageio-ffmpeg` installs a self-contained FFmpeg build for MP4 on common platforms; a system FFmpeg/FFprobe can also be used. Ollama + a local model and Piper + a reviewed Indonesian voice model are optional. See [INSTALLATION.md](INSTALLATION.md).

```bash
python -m venv .venv
# Windows PowerShell: .venv\\Scripts\\Activate.ps1
# Linux/macOS: source .venv/bin/activate
pip install -r requirements.txt
uvicorn backend.main:app --host 0.0.0.0 --port 8000
```

Open `http://localhost:8000`. Create a project using an idea such as:

> Seekor robot kecil yang tersesat di hutan menemukan sebuah desa rahasia.

Run the story stage, review/edit the draft, approve the story, then proceed through visual direction and storyboard. Approve the storyboard before artwork generation. Continue through animation, audio, subtitles, MP4 render and QA. The stages are retriable, project files persist under `data/projects/<uuid>/`, and a single scene can be re-illustrated without resetting the story.

API documentation is at `/docs`; health and provider readiness are at `/api/health`.

## What works today

- Responsive studio UI: overview, projects, story editor, character notes, storyboard, timeline/audio, agent monitor, asset library, provider settings and export center.
- Eleven named agent roles and a serial, dependency-checked task pipeline.
- Indonesian structured story scaffold; optional local Ollama/Qwen JSON generation.
- User approval gates for story and storyboard.
- Editable scene narration, descriptions and duration; individual artwork regeneration.
- Consistent recurring stylized 2D protagonist palette/shapes across generated scene plates.
- FFmpeg-rendered scene clips with time-varying pan/zoom, merged into MP4.
- Procedurally synthesized ambient music (normalized for playback) and timed Indonesian SRT; QA checks that the exported audio is non-silent. Narration still requires a configured local Piper voice model.
- Optional scene-timed Piper narration mixed with the ambient score using one selected voice; distinct character voices/lip sync are unavailable. No paid fallback.
- Per-project asset/checkpoint persistence, retries and error log.
- FFprobe metadata report when available, image decode QA and export preview/download.
- FAST, BALANCED and HIGH QUALITY labels, resolution and frame-rate settings. Higher quality costs more local render time/disk.

## Free-mode promise and costs

No paid service is required and the application does not contain Gemini, Hugging Face, Azure, subscription TTS, hosted image or hosted video requests. Local compute, power, model storage and the user's chosen model/voice license still matter. External free tiers can change and are not treated as permanently free. See [RESEARCH.md](RESEARCH.md) and [PROVIDERS.md](PROVIDERS.md).

## Documentation

- [Research and comparison](RESEARCH.md)
- [Architecture and workflow](ARCHITECTURE.md)
- [Providers and free-mode policy](PROVIDERS.md)
- [Installation and usage](INSTALLATION.md)
- [Environment configuration](.env.example)

## Known limitations

- No persistent distributed task broker or multi-user authentication; tasks are sequential local HTTP operations.
- Built-in story is a short editable Indonesian draft, not a research-backed LLM result. No internet research is run on a story premise.
- Artwork is procedural, not a prompt-to-image diffusion model; reference sheets are character-bible text, not AI-generated sheets.
- Camera motion is real pan/zoom motion, but characters are not rigged/animated; no lip-sync.
- Piper currently produces one combined narration track if configured. Voice choice, voice model terms and Indonesian pronunciation require human validation.
- Procedural score is minimal ambient audio, not a full composition/effects catalogue.
- SRT cues follow scene durations, not word-level forced alignment. Captions remain a separate `.srt` sidecar.
- FFmpeg with H.264/libx264 is required to export; codec and patent obligations depend on the installed build and jurisdiction.
- No guarantee of smooth 1080p rendering on low-memory devices. Start at 720p and a short story.
- CORS/authentication defaults are for a trusted local/dev environment; harden before exposing the API on a network.

Contributions should keep external adapters opt-in, document cost and license per exact model, and preserve an offline path. Do not silently fall back to a paid service.
