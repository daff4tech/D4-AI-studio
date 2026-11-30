from __future__ import annotations

import asyncio
import json
import math
import os
import re
import shutil
import subprocess
import time
import uuid
import wave
from datetime import datetime, timezone
from pathlib import Path
from typing import Any
from urllib.error import URLError
from urllib.request import Request, urlopen

from fastapi import FastAPI, HTTPException
from fastapi.responses import FileResponse
from fastapi.staticfiles import StaticFiles
from pydantic import BaseModel, Field
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
DATA = Path(os.getenv("STUDIO_DATA_DIR", ROOT / "data" / "projects"))
STATIC = ROOT / "app" / "static"
DATA.mkdir(parents=True, exist_ok=True)
app = FastAPI(title="DF4TECH AI Animation Studio", version="0.1.0", description="Local-first, free-mode animation production workspace")
app.mount("/static", StaticFiles(directory=STATIC), name="static")

AGENTS = [
    ("story_researcher", "Story Researcher", "Concept, theme & originality"),
    ("storywriter", "Storywriter", "Bahasa Indonesia script & continuity"),
    ("creative_director", "Creative Director", "Visual direction & pacing"),
    ("character_designer", "Character Designer", "Reusable character bible"),
    ("environment_designer", "Environment Designer", "Location & atmosphere"),
    ("storyboard_artist", "Storyboard Artist", "Shot design & scene prompts"),
    ("animation_engineer", "Animation Engineer", "2D motion & transitions"),
    ("voice_actor", "Voice Actor", "Indonesian narration & dialogue"),
    ("sound_designer", "Sound Designer", "Original procedural sound bed"),
    ("video_editor", "Video Editor", "Render, subtitles & export"),
    ("quality_inspector", "Quality Inspector", "Asset, timing & media checks"),
]
STAGES = [
    ("story", "Story & characters", "storywriter"),
    ("direction", "Visual direction", "creative_director"),
    ("storyboard", "Storyboard", "storyboard_artist"),
    ("art", "Scene artwork", "environment_designer"),
    ("animation", "2D animation", "animation_engineer"),
    ("audio", "Voice & sound", "voice_actor"),
    ("subtitles", "Subtitles", "video_editor"),
    ("render", "MP4 export", "video_editor"),
    ("qa", "Quality inspection", "quality_inspector"),
]

class CreateProject(BaseModel):
    title: str = Field(min_length=1, max_length=100)
    idea: str = Field(min_length=8, max_length=2000)
    style: str = "Storybook 2D"
    preset: str = "BALANCED"

class UpdateProject(BaseModel):
    title: str | None = None
    idea: str | None = None
    story: dict[str, Any] | None = None
    settings: dict[str, Any] | None = None

class Approval(BaseModel):
    approved: bool = True

class SceneUpdate(BaseModel):
    narration: str | None = None
    description: str | None = None
    duration: int | None = Field(default=None, ge=2, le=18)


def now() -> str:
    return datetime.now(timezone.utc).isoformat()

def safe_id(value: str) -> str:
    if not re.fullmatch(r"[a-f0-9-]{36}", value):
        raise HTTPException(404, "Project not found")
    return value

def project_dir(pid: str) -> Path:
    return DATA / safe_id(pid)

def read_project(pid: str) -> dict[str, Any]:
    path = project_dir(pid) / "project.json"
    if not path.exists():
        raise HTTPException(404, "Project not found")
    return json.loads(path.read_text(encoding="utf-8"))

def save_project(project: dict[str, Any]) -> None:
    project["updated_at"] = now()
    dest = project_dir(project["id"]) / "project.json"
    dest.parent.mkdir(parents=True, exist_ok=True)
    temp = dest.with_suffix(".tmp")
    temp.write_text(json.dumps(project, ensure_ascii=False, indent=2), encoding="utf-8")
    temp.replace(dest)

def log_event(project: dict[str, Any], message: str, kind: str = "info") -> None:
    project.setdefault("events", []).insert(0, {"at": now(), "message": message, "kind": kind})
    project["events"] = project["events"][:60]

def clean_text(value: str) -> str:
    return re.sub(r"\s+", " ", value).strip()

def story_fallback(idea: str) -> dict[str, Any]:
    """Small local Indonesian story-structure fallback; no external service or claim of LLM generation."""
    idea = clean_text(idea).rstrip(".")
    hero = "Nara"
    subject = idea[0].lower() + idea[1:] if idea else "sebuah petualangan kecil"
    title = "Jejak Cahaya di Rimba"
    char_name = "Bimo" if any(x in idea.lower() for x in ["robot", "android", "mesin"]) else "Nara"
    char_desc = ("Robot mungil berwarna tembaga, mata biru berbentuk bulat, antena pendek, dan tas kain hijau;" 
                 " bentuk serta warna itu dipertahankan di setiap adegan." if char_name == "Bimo" else
                 "Anak penjelajah berambut hitam ikal, jaket kuning kunyit, syal merah, dan tas selempang; bentuk serta warna dipertahankan.")
    scenes = [
        {"id":"scene-01","title":"Tersesat di antara pepohonan","location":"Hutan berkabut","duration":7,
         "description":f"{subject.capitalize()} membuka kisah saat tokoh utama menyadari dirinya tersesat di hutan yang luas.",
         "narration":f"Di tengah hutan yang sunyi, {char_name} berhenti dan melihat jalan setapak menghilang di balik kabut.","dialogue":f"{char_name}: Tenang, aku pasti menemukan jalan pulang.","camera":"Wide establishing shot, perlahan dolly-in"},
        {"id":"scene-02","title":"Cahaya dari balik pakis","location":"Jalur sungai kecil","duration":8,
         "description":f"Tokoh utama mengikuti kilau hangat dan menemukan petunjuk menuju sebuah tempat tersembunyi.",
         "narration":"Sebuah cahaya kecil berkelip di antara pakis. Rasa ingin tahu mengalahkan rasa takut.","dialogue":"Suara dari kejauhan: Ikuti kunang-kunang, sahabat.","camera":"Medium tracking shot, pan ke kanan"},
        {"id":"scene-03","title":"Desa yang dirahasiakan","location":"Desa di lembah hijau","duration":8,
         "description":"Kabut tersibak, memperlihatkan desa ramah yang tersembunyi di balik lembah.",
         "narration":f"Di balik pepohonan, {char_name} menemukan desa kecil yang belum pernah terlihat di peta.","dialogue":f"{char_name}: Aku menemukan kalian! Bolehkah aku beristirahat?","camera":"Reveal shot, tilt-up dan zoom-out"},
        {"id":"scene-04","title":"Pulang membawa cerita","location":"Alun-alun desa saat senja","duration":8,
         "description":"Warga desa menyambut sang pengelana; mereka berbagi peta agar perjalanan pulang terasa aman.",
         "narration":"Malam itu, mereka berbagi cerita dan menggambar peta baru. Tersesat pun berubah menjadi awal persahabatan.","dialogue":"Warga: Jalan pulang selalu lebih mudah jika ditempuh bersama.","camera":"Warm closing shot, slow pull-back"}
    ]
    return {"title":title,"language":"id-ID","logline":f"Sebuah kisah orisinal yang terinspirasi oleh premis pengguna: {idea}.",
            "theme":"Keberanian, rasa ingin tahu, dan persahabatan","characters":[{"name":char_name,"role":"Tokoh utama","description":char_desc,"voice":"Shared Piper voice (optional; local setup)"},{"name":"Lumi","role":"Pemandu desa","description":"Kunang-kunang mungil bercahaya keemasan dengan sayap transparan; aksen cahaya sama di seluruh adegan.","voice":"Shared Piper voice (optional; local setup)"}],
            "scenes":scenes,"quality_notes":["Draft lokal berbasis struktur cerita, bukan hasil model generatif.","Tinjau dan sunting dialog sebelum produksi."]}

def ollama_story(idea: str, title: str) -> tuple[dict[str, Any] | None, str | None]:
    base = os.getenv("OLLAMA_BASE_URL", "http://127.0.0.1:11434").rstrip("/")
    model = os.getenv("OLLAMA_MODEL", "qwen3:4b")
    prompt = f"Tulis cerita animasi Bahasa Indonesia orisinal dari ide ini: {idea!r}. Output JSON valid saja dengan fields title, language, logline, theme, characters[{{name,role,description,voice}}], scenes[{{id,title,location,duration,description,narration,dialogue,camera}}]. 4 adegan, durasi 5-10 detik, dialog natural, identitas visual konsisten. Jangan menyalin karya yang ada."
    try:
        req = Request(base + "/api/chat", data=json.dumps({"model":model,"messages":[{"role":"user","content":prompt}],"format":"json","stream":False,"options":{"temperature":0.7}}).encode(), headers={"Content-Type":"application/json"})
        with urlopen(req, timeout=90) as response:
            payload = json.loads(response.read().decode())
        result = json.loads(payload["message"]["content"])
        if not isinstance(result.get("scenes"), list) or not result["scenes"]:
            return None, "Ollama returned no scene list"
        result["language"] = "id-ID"
        return result, f"Ollama local · {model}"
    except (URLError, TimeoutError, ValueError, KeyError, OSError) as exc:
        return None, str(exc)

def make_scene_image(project: dict[str, Any], scene: dict[str, Any], index: int, dest: Path) -> None:
    w,h=960,540
    palettes=[("#101c36","#315d63","#f2b36d"),("#12233b","#456e68","#f6d890"),("#152641","#547a68","#ffcf79"),("#18233d","#76585b","#ffc27b")]
    sky,ground,glow=palettes[index%len(palettes)]
    im=Image.new("RGB",(w,h),sky); d=ImageDraw.Draw(im)
    # soft twilight gradient bands and layered hill parallax artwork
    for y in range(0,330,4):
        c=tuple(int(int(sky[j:j+2],16)*(1-y/1500)+int(glow[j:j+2],16)*(y/1500)) for j in (1,3,5))
        d.rectangle((0,y,w,y+4),fill=c)
    d.ellipse((690,55,810,175),fill="#ffe2a1")
    d.polygon([(0,330),(120,225),(240,340),(380,210),(560,350),(730,230),(960,330),(960,540),(0,540)],fill="#203d4b")
    d.polygon([(0,390),(150,285),(285,405),(470,290),(620,400),(790,275),(960,405),(960,540),(0,540)],fill=ground)
    # village huts in reveal / finale scenes
    if index >= 2:
        for x in (130,720):
            d.rectangle((x,330,x+110,415),fill="#d8a16c",outline="#553d46",width=4)
            d.polygon([(x-12,333),(x+55,270),(x+122,333)],fill="#76514a")
            d.rectangle((x+42,365,x+70,415),fill="#513e49")
    # layered jungle silhouettes
    for x in range(-15,w,95):
        d.rectangle((x,220,x+16,470),fill="#173c3a")
        d.ellipse((x-40,180,x+55,290),fill="#1a4c43")
        d.ellipse((x-30,135,x+35,240),fill="#23564a")
    # hero, deliberately simple persistent character silhouette and palette
    cx=445+int(math.sin(index*0.8)*16); cy=350
    d.ellipse((cx-45,cy+125,cx+55,cy+145),fill="#152734")
    d.rounded_rectangle((cx-38,cy+35,cx+38,cy+125),radius=18,fill="#c37945",outline="#f1c88c",width=3)
    d.ellipse((cx-34,cy-27,cx+34,cy+43),fill="#b67a4b",outline="#f1c88c",width=3)
    d.ellipse((cx-20,cy-5,cx-5,cy+10),fill="#74e8f0"); d.ellipse((cx+8,cy-5,cx+23,cy+10),fill="#74e8f0")
    d.line((cx,cy-27,cx+12,cy-52),fill="#e3b878",width=5); d.ellipse((cx+5,cy-61,cx+20,cy-46),fill="#ffd985")
    d.line((cx-27,cy+80,cx-65,cy+110),fill="#bb7547",width=12); d.line((cx+27,cy+80,cx+65,cy+105),fill="#bb7547",width=12)
    # fireflies
    for fx,fy in [(130,240),(320,180),(670,245),(790,180)]:
        d.ellipse((fx-5,fy-5,fx+5,fy+5),fill="#fff0ab"); d.ellipse((fx-13,fy-13,fx+13,fy+13),outline="#f8df92")
    # clear caption plate + metadata
    try: font=ImageFont.truetype("DejaVuSans.ttf",22); small=ImageFont.truetype("DejaVuSans.ttf",15)
    except OSError: font=ImageFont.load_default(); small=font
    d.rounded_rectangle((28,26,700,98),radius=15,fill="#0b1328")
    d.text((48,38),scene.get("title",f"Adegan {index+1}")[:46],font=font,fill="#fff2d6")
    d.text((50,72),scene.get("location","Hutan berbisik")[:70],font=small,fill="#b3c7cb")
    d.rounded_rectangle((28,492,932,530),radius=10,fill="#0b1328")
    d.text((44,501),f"{project.get('style','Storybook 2D').upper()}  /  {index+1:02d}   •   {scene.get('camera','slow cinematic pan')}",font=small,fill="#d4e1dd")
    dest.parent.mkdir(parents=True,exist_ok=True); im.save(dest,quality=92)

def make_srt(project: dict[str, Any], dest: Path) -> None:
    sec=0; blocks=[]
    for i,s in enumerate(project["story"]["scenes"],1):
        length=int(s.get("duration",7)); text=(s.get("narration","")+" "+s.get("dialogue","")).strip()
        def stamp(n: int) -> str:
            h=n//3600; m=(n%3600)//60; ss=n%60
            return f"{h:02d}:{m:02d}:{ss:02d},000"
        blocks.append(f"{i}\n{stamp(sec)} --> {stamp(sec+length)}\n{text}\n")
        sec+=length
    dest.write_text("\n".join(blocks),encoding="utf-8")

def ffmpeg_executable() -> str | None:
    system=shutil.which("ffmpeg")
    if system: return system
    try:
        import imageio_ffmpeg
        return imageio_ffmpeg.get_ffmpeg_exe()
    except (ImportError,RuntimeError,OSError): return None

def make_music(dest: Path, duration: int) -> None:
    # Original synthesized ambient score (harmonic pads + soft bell motif); no sampled recording.
    # Keep healthy playback loudness; FFmpeg applies final loudness normalization at export.
    rate=22050; duration=max(1,duration); total=duration*rate
    chords=[(110.00,164.81,220.00),(87.31,130.81,174.61),(98.00,146.83,196.00),(130.81,164.81,196.00)]
    melody=(440.00,523.25,659.25,587.33,523.25,392.00,440.00,329.63)
    dest.parent.mkdir(parents=True,exist_ok=True)
    with wave.open(str(dest),"wb") as out:
        out.setnchannels(1); out.setsampwidth(2); out.setframerate(rate)
        chunk=rate
        for start in range(0,total,chunk):
            data=bytearray()
            for n in range(start,min(start+chunk,total)):
                t=n/rate; fade=max(0,min(1,t/1.5,(duration-t)/1.5))
                chord=chords[int(t//7)%len(chords)]
                pad=sum(math.sin(2*math.pi*f*t)+0.18*math.sin(4*math.pi*f*t) for f in chord)/len(chord)
                note_pos=t%1.75; note=melody[int(t//1.75)%len(melody)]
                bell=(math.sin(2*math.pi*note*note_pos)+0.24*math.sin(4*math.pi*note*note_pos))*math.exp(-2.4*note_pos)
                # A warmer pad and gentle midrange motif are deliberately audible on laptop speakers.
                val=(0.29*pad+0.20*bell)*fade
                data.extend(int(max(-1,min(1,val))*32767).to_bytes(2,"little",signed=True))
            out.writeframes(data)

def create_video(project: dict[str, Any], folder: Path) -> tuple[bool,str]:
    ffmpeg=ffmpeg_executable()
    if not ffmpeg: return False,"FFmpeg unavailable. Install the project requirements (bundled imageio-ffmpeg) or system FFmpeg; scene assets and subtitles are retained."
    scenes=project["story"]["scenes"]
    fps=int(project.get("settings",{}).get("fps",24)); resolution=project.get("settings",{}).get("resolution","720p")
    size=(1280,720) if resolution=="720p" else (1920,1080)
    preset=str(project.get("settings",{}).get("preset","BALANCED")).upper()
    crf,preset_codec=("28","ultrafast") if preset=="FAST" else (("20","medium") if preset in {"HIGH QUALITY","HIGH_QUALITY"} else ("24","veryfast"))
    clips=[]
    for i,s in enumerate(scenes):
        img=folder/f"scene_{i+1:02d}.png"; clip=folder/f"clip_{i+1:02d}.mp4"
        frames=max(1,int(s.get("duration",7))*fps)
        # Real Ken Burns zoom/pan motion, not a still-image slideshow.
        zoom="min(zoom+0.0007,1.12)" if i%2==0 else "if(lte(zoom,1.0),1.12,max(1.0,zoom-0.0007))"
        vf=f"scale={size[0]}:{size[1]}:force_original_aspect_ratio=increase,crop={size[0]}:{size[1]},zoompan=z='{zoom}':x='iw/2-(iw/zoom/2)+sin(on/30)*12':y='ih/2-(ih/zoom/2)':d={frames}:s={size[0]}x{size[1]}:fps={fps},format=yuv420p"
        cmd=[ffmpeg,"-y","-loop","1","-i",str(img),"-vf",vf,"-frames:v",str(frames),"-r",str(fps),"-c:v","libx264","-preset",preset_codec,"-crf",crf,str(clip)]
        run=subprocess.run(cmd,capture_output=True,text=True,timeout=240)
        if run.returncode: return False,"FFmpeg scene render failed: "+run.stderr[-700:]
        clips.append(clip)
    concat=folder/"concat.txt"; concat.write_text("".join(f"file '{c.as_posix()}'\n" for c in clips),encoding="utf-8")
    silent=folder/"picture.mp4"; out=folder/"final.mp4"
    run=subprocess.run([ffmpeg,"-y","-f","concat","-safe","0","-i",str(concat),"-c","copy",str(silent)],capture_output=True,text=True,timeout=240)
    if run.returncode: return False,"Could not join scenes: "+run.stderr[-500:]
    music=folder/"original_ambient.wav"; duration=sum(int(s.get("duration",7)) for s in scenes)
    if not music.exists(): make_music(music,duration)
    srt=folder/"subtitles.srt"
    # Audio stage creates scene-bound narration WAVs only when the user configured Piper.
    voice_files=[folder/f"voice_scene_{i+1:02d}.wav" for i in range(len(scenes))]
    has_voice=bool(voice_files) and all(f.exists() and f.stat().st_size>1000 for f in voice_files)
    cmd=[ffmpeg,"-y","-i",str(silent),"-i",str(music)]
    if has_voice:
        for voice_file in voice_files: cmd += ["-i",str(voice_file)]
        filters=[]
        voice_labels=[]
        for i,scene in enumerate(scenes):
            duration=int(scene.get("duration",7)); label=f"v{i}"
            filters.append(f"[{i+2}:a]apad=pad_dur={duration},atrim=duration={duration},asetpts=PTS-STARTPTS[{label}]")
            voice_labels.append(f"[{label}]")
        filters.append(f"{''.join(voice_labels)}concat=n={len(scenes)}:v=0:a=1[voice]")
        filters.append("[1:a]volume=0.22[music];[music][voice]amix=inputs=2:duration=longest:dropout_transition=2[mixed]")
        cmd += ["-filter_complex",";".join(filters),"-map","0:v:0","-map","[mixed]"]
    else:
        cmd += ["-map","0:v:0","-map","1:a:0"]
    cmd += ["-c:v","copy","-c:a","aac","-b:a","160k","-af","loudnorm=I=-16:TP=-1.5:LRA=7","-shortest","-movflags","+faststart",str(out)]
    # Keep SRT as a separate file; avoids font-dependent burned-in captions and keeps broad playback support.
    run=subprocess.run(cmd,capture_output=True,text=True,timeout=240)
    if run.returncode: return False,"Final mux failed: "+run.stderr[-700:]
    probe=shutil.which("ffprobe")
    if probe:
        check=subprocess.run([probe,"-v","error","-show_entries","format=duration:stream=codec_type,width,height,r_frame_rate","-of","json",str(out)],capture_output=True,text=True,timeout=30)
        if check.returncode: return False,"FFprobe could not inspect output"
        project["render_report"]=json.loads(check.stdout)
    else:
        inspect=subprocess.run([ffmpeg,"-i",str(out)],capture_output=True,text=True,timeout=30)
        meta=inspect.stderr
        duration_match=re.search(r"Duration:\s*(\d{2}):(\d{2}):(\d{2}(?:\.\d+)?)",meta)
        video_match=re.search(r"Video:\s*([^,]+).*?(\d{3,5})x(\d{3,5}).*?(\d+(?:\.\d+)?)\s*fps",meta)
        audio_match=re.search(r"Audio:\s*([^,]+)",meta)
        if not video_match or not audio_match: return False,"FFmpeg inspection could not verify video and audio streams"
        duration=(int(duration_match.group(1))*3600+int(duration_match.group(2))*60+float(duration_match.group(3))) if duration_match else 0
        decode=subprocess.run([ffmpeg,"-v","error","-i",str(out),"-f","null","-"],capture_output=True,text=True,timeout=180)
        if decode.returncode: return False,"FFmpeg decode check failed: "+decode.stderr[-500:]
        project["render_report"]={"verification":"ffmpeg stream inspection + full decode (ffprobe not installed)","format":{"duration":duration},"streams":[{"codec_type":"video","codec":video_match.group(1).strip(),"width":int(video_match.group(2)),"height":int(video_match.group(3)),"r_frame_rate":video_match.group(4)+"/1"},{"codec_type":"audio","codec":audio_match.group(1).strip()}]}
    project["audio_note"]="Piper narration included." if has_voice else "Original ambient score included. Narration unavailable: configure a Piper executable and Indonesian voice model (PIPER_BIN, PIPER_MODEL)."
    return True,"MP4 rendered with camera motion, original score, and synchronized SRT sidecar. "+project["audio_note"]


def stage_action(project: dict[str, Any], stage: str) -> str:
    folder=project_dir(project["id"])/"assets"; folder.mkdir(parents=True,exist_ok=True)
    if stage=="story":
        model_story,err=ollama_story(project["idea"],project["title"])
        project["story"]=model_story or story_fallback(project["idea"])
        project["story_provider"]= "Ollama (local)" if model_story else "Built-in Indonesian story scaffold"
        if err and os.getenv("OLLAMA_BASE_URL"): log_event(project,"Ollama unavailable; using local story scaffold (no remote or paid fallback).", "warning")
        return f"Story structured in Bahasa Indonesia via {project['story_provider']}; {len(project['story']['scenes'])} scenes."
    if stage=="direction":
        project["direction"]={"style":project["style"],"palette":["forest midnight","moss teal","firefly gold","warm terracotta"],"camera_language":"Wide reveal → tracking medium → gentle pull-back","transition":"Soft luminance dissolve","pacing":"Family-friendly, deliberate; 7–8s scene beats"}
        return "Visual bible saved: palette, camera language and pacing locked for continuity."
    if not project.get("story"):
        raise ValueError("Approve or generate the story before continuing.")
    if stage=="storyboard":
        for idx,s in enumerate(project["story"]["scenes"]):
            s.setdefault("shot_id",f"SH{idx+1:02d}"); s.setdefault("camera","Slow cinematic pan")
            s.setdefault("prompt",f"{project['style']}, {s.get('description','')}, consistent character reference, warm rim lighting, deep layered forest, no text")
        project["storyboard_approved"]=False
        return f"Storyboard planned for {len(project['story']['scenes'])} scenes. Review each shot before proceeding."
    if stage=="art":
        for i,s in enumerate(project["story"]["scenes"]): make_scene_image(project,s,i,folder/f"scene_{i+1:02d}.png")
        return f"Rendered {len(project['story']['scenes'])} original illustrated scene plates and preserved them in the project folder."
    if stage=="animation":
        if not all((folder/f"scene_{i+1:02d}.png").exists() for i in range(len(project["story"]["scenes"]))):
            raise ValueError("Scene artwork missing. Retry the artwork stage first.")
        project["animation_mode"]="Layered 2D motion-comic: pan, zoom, parallax-style composition and scene transitions in FFmpeg. Optional ComfyUI/Wan workflows are not connected in this build."
        return "Motion plan prepared. Per-shot camera motion and transitions will be rendered by FFmpeg."
    if stage=="audio":
        piper=os.getenv("PIPER_BIN"); model=os.getenv("PIPER_MODEL"); voice_ready=bool(piper and model and Path(piper).exists() and Path(model).exists())
        voice_error=None
        if voice_ready:
            for old in folder.glob("voice_scene_*.wav"): old.unlink()
            for i,scene in enumerate(project["story"]["scenes"]):
                text=clean_text(scene.get("narration","")+" "+scene.get("dialogue",""))
                target=folder/f"voice_scene_{i+1:02d}.wav"
                try:
                    subprocess.run([piper,"--model",model,"--output_file",str(target)],input=text,text=True,capture_output=True,timeout=180,check=True)
                    with wave.open(str(target),"rb") as spoken: voice_seconds=spoken.getnframes()/spoken.getframerate()
                    # Protect the full utterance: subtitle and video timing use this updated scene duration.
                    scene["duration"]=max(int(scene.get("duration",7)),int(math.ceil(voice_seconds+0.3)))
                except (subprocess.SubprocessError,OSError,wave.Error,ZeroDivisionError) as exc:
                    voice_error=str(exc)
                    for partial in folder.glob("voice_scene_*.wav"): partial.unlink()
                    break
        else:
            for old in folder.glob("voice_scene_*.wav"): old.unlink()
        duration=sum(int(s.get("duration",7)) for s in project["story"]["scenes"])
        make_music(folder/"original_ambient.wav",duration)
        if voice_ready and not voice_error:
            project["audio_note"]="Piper Indonesian narration generated scene by scene using the configured single voice. Review pronunciation and voice/model terms."
            return "Original ambient score and scene-timed Piper narration created. The selected voice is reused for dialogue; distinct character voices are not available in this build."
        project["audio_note"]="Indonesian speech synthesis unavailable; only the original ambient score is included."
        if voice_error: log_event(project,"Piper synthesis failed; retained non-speech audio path: "+voice_error,"warning")
        return "Original procedural ambient score created. Voice generation unavailable until Piper and a licensed Indonesian voice model are configured." if not voice_error else "Original ambient score created. Piper failed; narration is unavailable. Check the configured executable/model."
    if stage=="subtitles":
        make_srt(project,folder/"subtitles.srt")
        return "Indonesian SRT subtitles created and timed to scene durations."
    if stage=="render":
        ok,msg=create_video(project,folder)
        if not ok: raise RuntimeError(msg)
        project["video_url"]=f"/api/projects/{project['id']}/video"
        return msg
    if stage=="qa":
        issues=[]; warnings=[]; assets=[]; audio_levels={}
        for i,s in enumerate(project["story"]["scenes"]):
            img=folder/f"scene_{i+1:02d}.png"
            if img.exists():
                try:
                    with Image.open(img) as im: im.verify()
                    assets.append(img.name)
                except Exception: issues.append(f"Scene image {i+1} corrupted")
            else: issues.append(f"Scene image {i+1} missing")
        video=folder/"final.mp4"
        if not video.exists(): issues.append("Final MP4 not found")
        media=project.get("render_report") or {}
        streams=media.get("streams",[])
        if video.exists() and streams:
            types={stream.get("codec_type") for stream in streams}
            if "video" not in types: issues.append("Media inspection: video stream missing")
            if "audio" not in types: issues.append("Media inspection: audio stream missing")
            duration=float(media.get("format",{}).get("duration",0) or 0)
            expected=sum(int(s.get("duration",7)) for s in project["story"]["scenes"])
            if duration<=0: issues.append("Media inspection: invalid video duration")
            elif abs(duration-expected)>max(2,expected*0.15): issues.append(f"Duration mismatch: expected about {expected}s, got {duration:.1f}s")
            video_stream=next((stream for stream in streams if stream.get("codec_type")=="video"),None)
            if video_stream:
                expected_size=(1280,720) if project.get("settings",{}).get("resolution")=="720p" else (1920,1080)
                if (video_stream.get("width"),video_stream.get("height"))!=expected_size: issues.append("Output resolution does not match selected profile")
                rate=video_stream.get("r_frame_rate","")
                try:
                    num,den=map(int,rate.split("/")); measured_fps=num/den
                    if abs(measured_fps-int(project.get("settings",{}).get("fps",24)))>0.1: issues.append("Frame rate does not match selected profile")
                except (ValueError,ZeroDivisionError,AttributeError): issues.append("Frame rate could not be verified")
        elif video.exists(): issues.append("FFprobe unavailable; stream and duration checks not performed")
        if video.exists():
            ffmpeg=ffmpeg_executable()
            if ffmpeg:
                levels=subprocess.run([ffmpeg,"-hide_banner","-i",str(video),"-vn","-af","volumedetect","-f","null","-"],capture_output=True,text=True,timeout=60)
                output=levels.stderr
                mean=re.search(r"mean_volume:\s*(-?inf|[-+]?\d+(?:\.\d+)?)\s*dB",output)
                peak=re.search(r"max_volume:\s*(-?inf|[-+]?\d+(?:\.\d+)?)\s*dB",output)
                if mean: audio_levels["mean_db"]=mean.group(1)
                if peak:
                    audio_levels["peak_db"]=peak.group(1)
                    if peak.group(1)=="-inf" or float(peak.group(1))<-40: issues.append("Audio stream is silent or too quiet to hear")
                if levels.returncode: issues.append("Could not analyze exported audio levels")
            if "unavailable" in str(project.get("audio_note","")).lower(): warnings.append("No speech narration: this export contains the original ambient score only.")
        subtitle_file=folder/"subtitles.srt"
        if subtitle_file.exists():
            subtitle_text=subtitle_file.read_text(encoding="utf-8")
            cues=re.findall(r"(?m)^\d+\s*\n\d{2}:\d{2}:\d{2},\d{3} -->",subtitle_text)
            if len(cues)!=len(project["story"]["scenes"]): issues.append("Subtitle cue count does not match scene count")
            end_times=re.findall(r"--> (\d{2}:\d{2}:\d{2},\d{3})",subtitle_text)
            if end_times:
                try:
                    hours,minutes,seconds=end_times[-1].replace(",",".").split(":")
                    last_end=int(hours)*3600+int(minutes)*60+float(seconds)
                    expected_subtitles=sum(int(s.get("duration",7)) for s in project["story"]["scenes"])
                    if abs(last_end-expected_subtitles)>0.1: issues.append("Subtitle end timing does not match scene timeline")
                except ValueError: issues.append("Subtitle timing format could not be verified")
        else: issues.append("SRT subtitle sidecar missing")
        report={"status":"passed" if not issues else "needs_attention","scenes_expected":len(project["story"]["scenes"]),"scene_assets_verified":len(assets),"audio_levels_db":audio_levels,"warnings":warnings,"issues":issues,"ffprobe":media,"checked_at":now()}
        project["qa"]=report
        return "Quality inspection passed: artwork, subtitle cues, media streams and non-silent audio are valid." if not issues else "Quality inspection needs attention: "+"; ".join(issues)
    raise ValueError("Unknown production stage")


def invalidate_downstream(project: dict[str, Any], stage_id: str) -> None:
    """Reset dependent checkpoints and remove only products that can no longer be trusted."""
    order=[s["id"] for s in project["stages"]]
    index=order.index(stage_id)
    for stage in project["stages"][index+1:]:
        stage.update(status="queued",error=None)
        stage.pop("completed_at",None)
    folder=project_dir(project["id"])/"assets"
    if not folder.exists(): return
    remove=[]
    if stage_id in {"story","direction","storyboard"}:
        remove=list(folder.iterdir())
        if stage_id=="story": project["approvals"].update({"story":False,"storyboard":False})
        elif stage_id in {"direction","storyboard"}: project["approvals"]["storyboard"]=False
    elif stage_id=="art":
        remove=[p for p in folder.iterdir() if p.name.startswith("scene_") or p.name.startswith("clip_") or p.name in {"picture.mp4","final.mp4"}]
    elif stage_id=="animation": remove=[p for p in folder.iterdir() if p.name.startswith("clip_") or p.name in {"picture.mp4","final.mp4"}]
    elif stage_id=="audio": remove=[p for p in folder.iterdir() if p.suffix in {".wav",".mp3"} or p.name=="final.mp4"]
    elif stage_id=="subtitles": remove=[p for p in folder.iterdir() if p.name in {"subtitles.srt","final.mp4"}]
    elif stage_id=="render": remove=[p for p in folder.iterdir() if p.name in {"final.mp4","picture.mp4"}]
    for path in remove:
        if path.is_file(): path.unlink()
        elif path.is_dir(): shutil.rmtree(path)
    if not (folder/"final.mp4").exists():
        project.pop("video_url",None)
        project.pop("render_report",None)

def active_stage_index(project: dict[str, Any]) -> int:
    return next((i for i,x in enumerate(project["stages"]) if x["status"]!="complete"),len(project["stages"]))

def public_project(project: dict[str, Any]) -> dict[str, Any]:
    result=dict(project)
    result["progress"]=round(sum(1 for x in project["stages"] if x["status"]=="complete")/len(project["stages"])*100)
    active=active_stage_index(project)
    result["agents"]=[{"id":i,"name":n,"role":r,"status":("working" if any(s["agent"]==i and s["status"]=="running" for s in project["stages"]) else "ready"),"tasks_done":sum(1 for x in project["stages"] if x["agent"]==i and x["status"]=="complete")} for i,n,r in AGENTS]
    result["assets"]=[{"name":p.name,"url":f"/api/projects/{project['id']}/assets/{p.name}","size":p.stat().st_size} for p in (project_dir(project["id"])/"assets").glob("*") if p.is_file() and p.name not in {"concat.txt","narration.txt"}]
    return result

@app.get("/")
def home(): return FileResponse(STATIC/"index.html")

@app.get("/api/health")
def health():
    ollama=bool(shutil.which("ollama")); ollama_running=False; ollama_models=[]
    base=os.getenv("OLLAMA_BASE_URL","http://127.0.0.1:11434").rstrip("/")
    try:
        with urlopen(base+"/api/tags",timeout=0.6) as response:
            tags=json.loads(response.read().decode())
            ollama_running=True
            ollama_models=[m.get("name","") for m in tags.get("models",[])]
    except (URLError,TimeoutError,ValueError,OSError): pass
    ffmpeg=bool(ffmpeg_executable()); ffprobe=bool(shutil.which("ffprobe"))
    piper=bool(os.getenv("PIPER_BIN") and os.getenv("PIPER_MODEL") and Path(os.getenv("PIPER_BIN","")).exists() and Path(os.getenv("PIPER_MODEL","")).exists())
    return {"status":"ok","mode":"PERMANENT FREE MODE","providers":{"story":{"name":"Ollama local","configured":ollama_running,"installed":ollama,"models":ollama_models,"cost":"free-local"},"illustration":{"name":"Built-in 2D artwork","configured":True,"cost":"free-local"},"tts":{"name":"Piper local","configured":piper,"cost":"free-local"},"video":{"name":"FFmpeg","configured":ffmpeg,"cost":"free-local"}},"tools":{"ffmpeg":ffmpeg,"ffprobe":ffprobe},"notice":"Paid cloud providers are intentionally not implemented or called."}

@app.get("/api/projects")
def list_projects():
    result=[]
    for p in DATA.glob("*/project.json"):
        try: result.append(public_project(json.loads(p.read_text(encoding="utf-8"))))
        except (ValueError,OSError): continue
    return sorted(result,key=lambda x:x.get("updated_at",""),reverse=True)

@app.post("/api/projects")
def create_project(data: CreateProject):
    pid=str(uuid.uuid4()); folder=DATA/pid; folder.mkdir(parents=True)
    preset=data.preset.upper()
    profile={"FAST":{"resolution":"720p","fps":24},"BALANCED":{"resolution":"720p","fps":24},"HIGH QUALITY":{"resolution":"1080p","fps":30}}
    project={"id":pid,"title":clean_text(data.title),"idea":clean_text(data.idea),"style":data.style,"settings":{"preset":preset,**profile.get(preset,profile["BALANCED"])},"created_at":now(),"updated_at":now(),"story":None,"stages":[{"id":sid,"name":name,"agent":agent,"status":"queued","attempts":0,"error":None} for sid,name,agent in STAGES],"events":[],"approvals":{"story":False,"characters":False,"storyboard":False}}
    log_event(project,"Project created. Permanent FREE MODE is active.")
    save_project(project)
    return public_project(project)

@app.get("/api/projects/{pid}")
def get_project(pid: str): return public_project(read_project(pid))

@app.patch("/api/projects/{pid}")
def update_project(pid: str, data: UpdateProject):
    project=read_project(pid)
    for key,value in data.model_dump(exclude_none=True).items():
        if key in {"title","idea","story"}: project[key]=value
        elif key=="settings":
            changed=any(project.get("settings",{}).get(k)!=v for k,v in value.items())
            project["settings"].update(value)
            if changed and any(s["id"]=="render" and s["status"]=="complete" for s in project["stages"]): invalidate_downstream(project,"render")
    log_event(project,"Project details updated."); save_project(project)
    return public_project(project)

@app.post("/api/projects/{pid}/stages/{stage_id}/run")
async def run_stage(pid: str, stage_id: str):
    project=read_project(pid)
    item=next((s for s in project["stages"] if s["id"]==stage_id),None)
    if not item: raise HTTPException(404,"Stage not found")
    # Respect approval gates. Story can run initially; direction requires approved story, storyboard requires direction.
    if stage_id!="story":
        index=next(i for i,s in enumerate(project["stages"]) if s["id"]==stage_id)
        for prior in project["stages"][:index]:
            if prior["status"]!="complete": raise HTTPException(409,f"Complete {prior['name']} before this stage")
        if stage_id=="direction" and not project.get("approvals",{}).get("story"):
            raise HTTPException(409,"Approve the story checkpoint before visual direction.")
        if stage_id=="art" and not project.get("approvals",{}).get("storyboard"):
            raise HTTPException(409,"Approve the storyboard checkpoint before generating scene artwork.")
    if item.get("status")=="running": raise HTTPException(409,"Stage is already running")
    invalidate_downstream(project,stage_id)
    item.update(status="running",attempts=item.get("attempts",0)+1,error=None,started_at=now()); save_project(project)
    try:
        message=await asyncio.to_thread(stage_action,project,stage_id)
        item.update(status="complete",completed_at=now(),error=None)
        log_event(project,message,"success")
        if stage_id in {"story","storyboard"}: project["approvals"][stage_id]=False
        save_project(project)
        return public_project(project)
    except Exception as exc:
        item.update(status="failed",error=str(exc),failed_at=now()); log_event(project,f"{item['name']} failed: {exc}","error"); save_project(project)
        raise HTTPException(500,str(exc))

@app.post("/api/projects/{pid}/stages/{stage_id}/retry")
async def retry_stage(pid: str, stage_id: str):
    project=read_project(pid); item=next((s for s in project["stages"] if s["id"]==stage_id),None)
    if not item: raise HTTPException(404,"Stage not found")
    item["status"]="queued"; item["error"]=None; save_project(project)
    return await run_stage(pid,stage_id)

@app.post("/api/projects/{pid}/approve/{checkpoint}")
def approve(pid: str, checkpoint: str, body: Approval):
    project=read_project(pid)
    if checkpoint not in project["approvals"]: raise HTTPException(404,"Approval checkpoint not found")
    stage=next(s for s in project["stages"] if s["id"]==checkpoint)
    if stage["status"]!="complete": raise HTTPException(409,"Generate this stage before approving")
    project["approvals"][checkpoint]=body.approved
    log_event(project,f"{checkpoint.title()} {'approved' if body.approved else 'returned for revision'} by user.")
    save_project(project); return public_project(project)

@app.patch("/api/projects/{pid}/scenes/{scene_id}")
def edit_scene(pid: str, scene_id: str, data: SceneUpdate):
    project=read_project(pid)
    if not project.get("story"): raise HTTPException(409,"Generate story first")
    scene=next((s for s in project["story"]["scenes"] if s["id"]==scene_id),None)
    if scene is None: raise HTTPException(404,"Scene not found")
    for key,value in data.model_dump(exclude_none=True).items(): scene[key]=value
    # Editing a shot invalidates downstream products only for that scene and dependent final render.
    folder=project_dir(pid)/"assets"; idx=project["story"]["scenes"].index(scene)
    image=folder/f"scene_{idx+1:02d}.png"
    if image.exists(): image.unlink()
    for dependent in ("art","animation","audio","subtitles","render","qa"):
        st=next((x for x in project["stages"] if x["id"]==dependent),None)
        if st and st["status"]=="complete": st.update(status="queued",error=None)
    for filename in ("final.mp4","picture.mp4","subtitles.srt"):
        f=folder/filename
        if f.exists(): f.unlink()
    project.pop("video_url",None); project.pop("render_report",None)
    log_event(project,f"Scene {idx+1} edited; dependent assets marked for regeneration.","warning"); save_project(project)
    return public_project(project)

@app.post("/api/projects/{pid}/scenes/{scene_id}/artwork")
def regenerate_scene_artwork(pid: str, scene_id: str):
    project=read_project(pid)
    if not project.get("story"):
        raise HTTPException(409,"Generate story first")
    scene=next((s for s in project["story"]["scenes"] if s["id"]==scene_id),None)
    if scene is None:
        raise HTTPException(404,"Scene not found")
    index=project["story"]["scenes"].index(scene)
    folder=project_dir(pid)/"assets"
    make_scene_image(project,scene,index,folder/f"scene_{index+1:02d}.png")
    for stage_id in ("animation","render","qa"):
        stage=next((s for s in project["stages"] if s["id"]==stage_id),None)
        if stage and stage["status"]=="complete": stage.update(status="queued",error=None)
    for filename in ("final.mp4","picture.mp4"):
        target=folder/filename
        if target.exists(): target.unlink()
    project.pop("video_url",None); project.pop("render_report",None)
    log_event(project,f"Regenerated artwork for scene {index+1}; downstream render and QA are queued.","success")
    save_project(project)
    return public_project(project)

@app.get("/api/projects/{pid}/assets/{filename}")
def get_asset(pid: str, filename: str):
    if Path(filename).name!=filename: raise HTTPException(400,"Invalid filename")
    path=project_dir(pid)/"assets"/filename
    if not path.is_file(): raise HTTPException(404,"Asset not found")
    return FileResponse(path)

@app.get("/api/projects/{pid}/video")
def get_video(pid: str):
    path=project_dir(pid)/"assets"/"final.mp4"
    if not path.exists(): raise HTTPException(404,"Video not rendered")
    return FileResponse(path,media_type="video/mp4")

@app.delete("/api/projects/{pid}")
def delete_project(pid: str):
    folder=project_dir(pid)
    if not folder.exists(): raise HTTPException(404,"Project not found")
    shutil.rmtree(folder); return {"deleted":True}

@app.get("/api/providers")
def providers(): return health()["providers"]

@app.get("/api/projects/{pid}/export/subtitles")
def get_subtitles(pid: str):
    path=project_dir(pid)/"assets"/"subtitles.srt"
    if not path.exists(): raise HTTPException(404,"Subtitles not generated")
    return FileResponse(path,media_type="application/x-subrip",filename="subtitles.srt")
