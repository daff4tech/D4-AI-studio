# Architecture

## Design goals

1. Local execution is the primary production boundary; no service can charge a user as a result of an automatic fallback.
2. Every task is attributable to a named production agent and checkpointed in a project JSON file.
3. Stage retries reuse approved story and previous stages; scene artwork can be regenerated independently.
4. Artifacts remain inspectable and are stored in each project folder.
5. Missing local tools are shown as unavailable, not represented as successful AI outputs.

## Component map

```text
Browser UI (HTML/CSS/JS, same origin)
  └── FastAPI JSON API (backend/main.py)
      ├── Project and checkpoint store: data/projects/<uuid>/project.json
      ├── Stage orchestrator (11 named roles, serial dependency graph)
      ├── Text adapter: Ollama local REST (optional) → explicit deterministic Indonesian scaffold
      ├── Local illustration: Pillow scene-plate renderer
      ├── Motion/render: FFmpeg zoom-pan scene clips + concat + original synthesized WAV
      ├── Optional speech: explicitly configured Piper executable + voice model
      └── SRT + QA: deterministic scene timing, Pillow image checks, FFprobe report when installed
```

### Technology selection

| Layer | Selection | Rationale |
|---|---|---|
| UI | Responsive vanilla JS/CSS/HTML | No build service, no CDN runtime dependency, can be served by local FastAPI and previewed same-origin |
| API | FastAPI + Pydantic | Typed JSON APIs, interactive OpenAPI at `/docs`, async-compatible endpoints |
| Persistence | Per-project JSON checkpoints | Human-readable local-first state, no mandatory database server; suitable for the current single-user local prototype |
| Artwork | Pillow | Stable CPU-capable 2D drawing; avoids heavy model download and hidden inference dependency |
| Animation | FFmpeg (system executable or `imageio-ffmpeg` wheel) | Mature local encode/composition pipeline; creates actual time-varying camera motion per scene. Bundled wheel increases install download size (~tens of MB); system FFmpeg is preferred if already installed |
| Speech | Piper optional | Offline path with voice-license responsibility kept explicit |
| Story model | Ollama optional | Simple local REST adapter and user-controlled model selection; deterministic fallback preserves no-model use |

## Agent responsibility and data contracts

Agent metadata in `backend/main.py` has a stable `id`, display name, and role description. Pipeline tasks use stage objects:

```json
{"id":"story","name":"Story & characters","agent":"storywriter","status":"queued","attempts":0,"error":null}
```

A stage is `queued`, `running`, `complete`, or `failed`; start/completion timestamps and latest error are persisted. The orchestrator runs one stage action at a time, maintains prerequisite order, and requires explicit human approval for the story and storyboard checkpoints. `project.json` is shared project memory; each scene has stable IDs and structured narration/dialogue/shot fields.

The specialist roles are: Story Researcher, Storywriter, Creative Director, Character Designer, Environment Designer, Storyboard Artist, Animation Engineer, Voice Actor, Sound Designer, Video Editor, Quality Inspector. Some are implemented as responsibilities within deterministic stage functions rather than separate model calls. This avoids eleven independent story regenerations and makes the work repeatable. Each agent's completion count and active status are derived from stage state.

## Production workflow / checkpoints

```text
idea → story + character bible [approval]
     → visual direction
     → storyboard [approval]
     → scene artwork
     → motion plan
     → audio (original score; Piper optional)
     → SRT subtitles
     → FFmpeg MP4 render
     → image / FFprobe QA
```

Every action persists state and assets. A failed task persists its error; retry calls that stage only. A scene-specific artwork retry invalidates the final video and QA only. Editing a scene invalidates dependent artwork/audio/subtitle/render/QA assets and retains other story state. Server restart resumes from persisted state. There is no independent broker such as Celery/Redis in this local prototype; tasks are synchronous HTTP stage actions dispatched to a worker thread, so long renders occupy the request until finished. For larger concurrent deployments, move the task execution behind a durable queue (e.g. SQLite-backed worker) before adding more concurrency.

## Provider boundary and free-mode safety

The runtime has no cloud provider adapters for Gemini, HF, image hosting, video hosting, Azure or Edge TTS. The only AI-style external process supported is a local Ollama HTTP server configured by `OLLAMA_BASE_URL` (default loopback) and optional `OLLAMA_MODEL`; if unavailable, the built-in story scaffold is selected and logged as such. The optional TTS process uses `PIPER_BIN` and `PIPER_MODEL`. It is never reached unless both are set and both paths exist. Paid provider URLs are not called. Browser requests are same-origin and wildcard CORS is disabled.

`/api/health` reports capability readiness, not model quality. Secrets are not stored in project JSON. Do not expose the unauthenticated API to untrusted users; add authentication, request limits, storage isolation and deployment-specific origin controls before network deployment.

## Media pipeline details

- Pillow writes 960×540 PNG scene plates, with recurring hero palette and environment layers.
- FFmpeg turns each plate into its own MP4 with time-varying zoom and sinusoidal pan, then concatenates clips. This is genuine camera motion but not articulated character movement, lip-sync or diffusion-generated motion.
- Original ambient WAV is synthesized from chord pads and a soft bell motif; no sampled composition is included. FFmpeg loudness-normalizes the exported track for ordinary playback, and QA checks audio peak/mean levels to catch silent exports.
- Scene-aligned subtitles are emitted in an SRT sidecar. MP4 currently carries audio streams and keeps SRT separate for broad player compatibility.
- If configured Piper synthesis succeeds, one local voice is generated scene by scene from narration plus dialogue; scene duration is extended when needed before SRT timing. FFmpeg mixes speech with the ambient bed at a lower music level. Distinct per-character voices, expressive prosody and lip sync are not available. UI reports missing TTS clearly.
- FFprobe writes its JSON report when installed. Without it, FFmpeg parses stream metadata and performs a full decode check. QA also verifies every scene image, subtitle cue count and expected duration.

## Data and filesystem layout

```text
data/projects/<uuid>/
  project.json
  assets/
    scene_01.png ... scene_NN.png
    clip_01.mp4 ... clip_NN.mp4
    picture.mp4
    original_ambient.wav
    voice_scene_01.wav ... voice_scene_NN.wav (optional)
    subtitles.srt
    final.mp4
    concat.txt / narration.txt (temporary/intermediate)
```

Set `STUDIO_DATA_DIR` for an alternate local storage root. Keep generated media out of Git.

## APIs

- `GET /api/health`, `/api/providers`, `/api/projects`
- `POST /api/projects`, `GET/PATCH/DELETE /api/projects/{id}`
- `POST /api/projects/{id}/stages/{stage}/run` and `/retry`
- `POST /api/projects/{id}/approve/{story|storyboard}`
- `PATCH /api/projects/{id}/scenes/{scene_id}`
- `POST /api/projects/{id}/scenes/{scene_id}/artwork`
- `GET /api/projects/{id}/assets/{filename}`, `/video`, `/export/subtitles`

OpenAPI UI: `/docs`.

## Deployment boundaries

This app is a local-first creative tool. Vercel/serverless functions are not appropriate for long GPU inference, FFmpeg renders, large local model weights, or persistent project folders. Deploy the frontend separately only if needed; keep the processing engine and media storage on a user-controlled machine or dedicated infrastructure with explicit budgets and controls.
