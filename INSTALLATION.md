# Installation and operation

## Google Colab

For a guided cloud-notebook launch, open [`notebooks/DF4TECH_AI_Animation_Studio_Colab.ipynb`](https://colab.research.google.com/github/daff4tech/D4-AI-studio/blob/arena/6b2e85bc-d4-ai-studio/notebooks/DF4TECH_AI_Animation_Studio_Colab.ipynb) in Colab and run the setup cells. It mounts Google Drive for project storage and starts the app within that runtime. Google controls free-runtime availability, idle disconnects and GPU availability; the application itself makes no paid API calls. Do not treat Colab as a persistent production server.

## Local prerequisites

- Python 3.10 or later (64-bit recommended).
- Git checkout of this project.
- **For MP4:** install project requirements; `imageio-ffmpeg` provides a packaged FFmpeg executable on common platforms. A system FFmpeg on `PATH` is also supported and preferred. FFprobe improves media-report detail; without it, the application inspects and fully decodes with FFmpeg.
- Optional: Ollama plus a compatible local instruct model. The app will not download models for you.
- Optional: Piper CLI plus an Indonesian voice model whose exact terms you reviewed.

The story draft, scene artwork, SRT and original ambient audio can be generated with no GPU. Full-resolution video can take substantial CPU time and disk. GPU-heavy diffusion models are not installed by this project.

## 2. Install

### Linux

```bash
python3 -m venv .venv
source .venv/bin/activate
python -m pip install --upgrade pip
pip install -r requirements.txt
```

Optional: install system FFmpeg/FFprobe using your operating system's trusted package manager (the bundled Python wheel provides FFmpeg on common platforms; FFprobe is optional). Package names/codec configuration vary; confirm `ffmpeg -version` and `ffprobe -version`.

### Windows PowerShell

```powershell
py -3 -m venv .venv
.venv\Scripts\Activate.ps1
python -m pip install --upgrade pip
pip install -r requirements.txt
```

Install an FFmpeg build from a source you trust, add its `bin` folder to PATH, then open a new PowerShell and verify `ffmpeg -version`.

## 3. Configure optional local providers

The app reads environment variables directly; `.env.example` documents values but a `.env` file is not loaded automatically.

**Ollama:** install and run Ollama; download a model yourself; set `OLLAMA_MODEL` to its exact installed tag. Defaults: `OLLAMA_BASE_URL=http://127.0.0.1:11434`, `OLLAMA_MODEL=qwen3:4b`. If the model is not installed/responding, story stage uses the built-in Indonesian scaffold and records the fallback. The app never calls Gemini or a paid endpoint.

**Piper:** set absolute `PIPER_BIN` and `PIPER_MODEL` paths. No voice is downloaded automatically. Check the selected `id_ID` model card and license. A model file alone may need its companion config depending on Piper package/version. If synthesis fails, the MP4 is still allowed to contain the original ambient track and the UI explains narration is unavailable; no alternate paid provider is called.

Example shell config:

```bash
export OLLAMA_MODEL='qwen3:4b'
export PIPER_BIN='/absolute/path/to/piper'
export PIPER_MODEL='/absolute/path/to/id_ID_voice.onnx'
```

PowerShell:

```powershell
$env:OLLAMA_MODEL = 'qwen3:4b'
$env:PIPER_BIN = 'C:\tools\piper\piper.exe'
$env:PIPER_MODEL = 'C:\voices\id_ID_voice.onnx'
```

## 4. Start

From the repository root:

```bash
uvicorn backend.main:app --host 0.0.0.0 --port 8000
```

Browse to `http://localhost:8000`. In a hosted development preview, the UI talks to its own origin using relative `/api` routes; do not point browser code at `localhost` for a different backend.

## 5. Build and export a short film

1. Choose **New animation**, enter project name, Indonesian idea, style and preset.
2. Run **Story & characters**. Built-in draft is local; if Ollama is installed/configured, a JSON script may be produced locally. Review its provider label.
3. Edit title/logline/scenes; approve story checkpoint.
4. Run visual direction and storyboard, edit the shots/dialogue, approve storyboard.
5. Run artwork → motion plan → audio → subtitles → MP4 export → QA.
6. Use the scene canvas, timeline, asset library and export center to review. Scene art can be regenerated individually. Editing dialogue/visual description invalidates dependent outputs.
7. Download `final.mp4` and `subtitles.srt`. Assets and project JSON remain on disk.

For a first smoke test, use 4 short scenes at 720p. Change to 1080p or 30 FPS only after checking render time and available disk.

## 6. Data, logs, and recovery

Default data root: `data/projects/`. Each UUID project has a readable `project.json`, `assets/` outputs and event history. Restarting the server reloads projects automatically. Set `STUDIO_DATA_DIR` before launch to move data to a larger local volume. Generated assets are ignored by Git.

Errors remain on the failed stage and in the event log. Correct the local tool/configuration and retry that stage. Scene edit/regeneration retains upstream story and invalidates downstream media.

## 7. Troubleshooting

- **UI/API does not load:** confirm the virtual environment is active and Uvicorn is serving port 8000; check server logs.
- **Ollama fallback:** verify Ollama is running, model tag exists (`ollama list`), and the configured URL is accessible from the API process. No network AI fallback is attempted.
- **Artwork missing:** rerun Scene artwork after story/storyboard is approved.
- **MP4 export unavailable:** confirm `imageio-ffmpeg` installed or a system `ffmpeg` on the API process PATH. An FFmpeg build without `libx264` cannot use the current encoder. Scene artwork and SRT are retained when render fails.
- **Piper narration absent:** confirm both executable and model paths, CLI version/flags, model configuration and compatible Indonesian voice. Inspect logs and voice model card; Piper is optional.
- **Slow render / disk:** use 720p, 24 FPS, fewer/shorter scenes and FAST preset. No throughput promise is made for CPU rendering.
- **Access from network:** do not expose this unauthenticated development server to untrusted users. Add auth, origin allowlist, request limits and storage isolation first.
