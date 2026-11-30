import json
import pytest
from fastapi.testclient import TestClient
from backend import main


def test_full_free_mode_story_to_mp4(tmp_path, monkeypatch):
    if not main.ffmpeg_executable():
        pytest.skip("FFmpeg is unavailable")
    monkeypatch.setattr(main, "DATA", tmp_path / "projects")
    main.DATA.mkdir(parents=True)
    client = TestClient(main.app)
    created = client.post("/api/projects", json={"title": "Robot di Rimba", "idea": "Seekor robot kecil yang tersesat di hutan menemukan sebuah desa rahasia."}).json()
    pid = created["id"]
    def run(stage):
        response=client.post(f"/api/projects/{pid}/stages/{stage}/run",json={})
        assert response.status_code==200,response.text
        return response.json()
    run("story")
    client.post(f"/api/projects/{pid}/approve/story",json={"approved":True})
    # Keep this integration test short while exercising each asset, subtitle and actual encoder stage.
    state=client.get(f"/api/projects/{pid}").json()
    for scene in state["story"]["scenes"]:
        response=client.patch(f"/api/projects/{pid}/scenes/{scene['id']}",json={"duration":2})
        assert response.status_code==200,response.text
    run("direction"); run("storyboard")
    client.post(f"/api/projects/{pid}/approve/storyboard",json={"approved":True})
    run("art"); run("animation"); run("audio"); run("subtitles"); state=run("render")
    video=client.get(f"/api/projects/{pid}/video")
    assert video.status_code==200
    assert video.content[:4]==b"\x00\x00\x00\x18" or video.content[4:8]==b"ftyp"
    assert state["render_report"]["streams"]
    qa=run("qa")["qa"]
    assert qa["status"]=="passed",qa
    assert qa["scene_assets_verified"]==4
    assert float(qa["audio_levels_db"]["peak_db"])>-12,qa["audio_levels_db"]
    assert client.get(f"/api/projects/{pid}/export/subtitles").status_code==200
    saved=json.loads((main.DATA/pid/"project.json").read_text())
    assert saved["stages"][-1]["status"]=="complete"
