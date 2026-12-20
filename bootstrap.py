"""Prepare the pinned JUCE 8.0.12 source or use the bundled release copy."""
from hashlib import sha256
from pathlib import Path
from subprocess import check_output, run

JUCE = Path(__file__).resolve().parent / "JUCE"
REV = "29396c22c93392d6738e021b83196283d6e4d850"
UPSTREAM = "16031325b31be2e32b23689f07338bd6c631941475b9bbf87d176d1f2565c202"
PATCHED = "88ec8a5b4de681572234509f93440e673c3274b5e84237c6c8583d5aef884ef7"


def prepare():
    if JUCE.is_symlink():
        raise SystemExit("Expected a local JUCE directory, not a symlink.")
    if not JUCE.exists():
        run(["git", "-c", "core.autocrlf=false", "clone", "--depth", "1", "--branch", "8.0.12",
             "https://github.com/juce-framework/JUCE.git", str(JUCE)], check=True)
    if (JUCE / ".git").exists():
        head = check_output(["git", "-C", str(JUCE), "rev-parse", "HEAD"], text=True).strip()
        if head != REV:
            raise SystemExit("Unexpected JUCE revision; refusing to patch.")
    wrapper = JUCE / "modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp"
    if wrapper.resolve() != wrapper or not wrapper.is_file():
        raise SystemExit("Expected a regular VST3 wrapper inside JUCE.")
    original = wrapper.read_bytes()
    digest = sha256(original).hexdigest()
    if digest == PATCHED:
        print("JUCE VST3 host menu guard verified.")
        return
    if digest != UPSTREAM:
        raise SystemExit("Unknown JUCE wrapper or line endings; no changes made.")
    anchor = b"            return std::make_unique<EditorContextMenu> (editor, menu);"
    guard = b"            if (menu == nullptr)\r\n                return {};\r\n"
    patched = original.replace(anchor, guard + anchor, 1)
    if sha256(patched).hexdigest() != PATCHED:
        raise SystemExit("Patch mismatch; no changes made.")
    wrapper.write_bytes(patched)
    print("JUCE VST3 host menu guard applied.")


if __name__ == "__main__":
    prepare()
