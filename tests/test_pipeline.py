import json
from pathlib import Path

from fastapi.testclient import TestClient

from backend import main


def setup_client(tmp_path, monkeypatch):
    monkeypatch.setattr(main, "DATA", tmp_path / "projects")
    main.DATA.mkdir(parents=True)
    return TestClient(main.app)


def create(client, idea="Seekor robot kecil yang tersesat di hutan menemukan sebuah desa rahasia."):
    res = client.post("/api/projects", json={"title": "Robot di Rimba", "idea": idea})
    assert res.status_code == 200
    return res.json()


def run(client, project, stage):
    return client.post(f"/api/projects/{project['id']}/stages/{stage}/run", json={})


def test_free_health_and_story_approval_gate(tmp_path, monkeypatch):
    client = setup_client(tmp_path, monkeypatch)
    health = client.get("/api/health").json()
    assert health["mode"] == "PERMANENT FREE MODE"
    assert "paid" in health["notice"].lower()
    p = create(client)
    assert run(client, p, "story").status_code == 200
    state = client.get(f"/api/projects/{p['id']}").json()
    assert state["story"]["language"] == "id-ID"
    assert len(state["story"]["scenes"]) >= 3
    assert "Bimo" in [c["name"] for c in state["story"]["characters"]]
    assert run(client, p, "direction").status_code == 409
    assert client.post(f"/api/projects/{p['id']}/approve/story", json={"approved": True}).status_code == 200
    assert run(client, p, "direction").status_code == 200


def test_pipeline_order_edit_and_individual_art_regeneration(tmp_path, monkeypatch):
    client = setup_client(tmp_path, monkeypatch)
    p = create(client)
    assert run(client, p, "story").status_code == 200
    client.post(f"/api/projects/{p['id']}/approve/story", json={"approved": True})
    assert run(client, p, "direction").status_code == 200
    assert run(client, p, "storyboard").status_code == 200
    assert run(client, p, "art").status_code == 409
    client.post(f"/api/projects/{p['id']}/approve/storyboard", json={"approved": True})
    response = run(client, p, "art")
    assert response.status_code == 200, response.text
    state = response.json()
    assert len([a for a in state["assets"] if a["name"].endswith(".png")]) == len(state["story"]["scenes"])
    scene_id = state["story"]["scenes"][0]["id"]
    edit = client.patch(f"/api/projects/{p['id']}/scenes/{scene_id}", json={"narration": "Kini, Bimo melihat cahaya kecil."})
    assert edit.status_code == 200
    regen = client.post(f"/api/projects/{p['id']}/scenes/{scene_id}/artwork", json={})
    assert regen.status_code == 200
    assert regen.json()["stages"][4]["status"] == "queued"


def test_persistence_and_subtitle_timing(tmp_path, monkeypatch):
    client = setup_client(tmp_path, monkeypatch)
    p = create(client)
    run(client, p, "story")
    client.post(f"/api/projects/{p['id']}/approve/story", json={"approved": True})
    run(client, p, "direction")
    run(client, p, "storyboard")
    client.post(f"/api/projects/{p['id']}/approve/storyboard", json={"approved": True})
    run(client, p, "art")
    run(client, p, "animation")
    run(client, p, "audio")
    result = run(client, p, "subtitles")
    assert result.status_code == 200
    srt = client.get(f"/api/projects/{p['id']}/export/subtitles")
    assert srt.status_code == 200
    assert "Bimo" in srt.text
    saved = json.loads((main.DATA / p["id"] / "project.json").read_text())
    assert saved["stages"][6]["status"] == "complete"
    assert client.get(f"/api/projects/{p['id']}/assets/scene_01.png").status_code == 200
