# Parallax release checklist

Publish each completed and tested version to `BAMBAM030/parallax` with matching sources and VST3 download. Do not mirror work in progress or upload on a timer.

1. Verify account, remote, branch, version, licensing and release scope. Preserve plug-in and parameter identities. Update version, documentation and dedicated editor image. Keep local revisions, builds, DAW sessions, credentials, personal metadata and imported samples out of Git.
2. Check the pinned JUCE revision and wrapper guard. Run the tests documented in README, external VST3 host comparison with the previous version, and pluginval with GUI. Verify the signed final bundle, architecture and deployment target. Stop on failure.
3. Stage an explicit allowlist. Inspect the diff, test results and privacy scan before commit. Push without force; compare the remote main commit to the reviewed local commit.
4. Use a fresh `vX.Y.Z` tag pointing at that commit. Package the verified bundle plus complete corresponding sources in `Source/`, including the exact modified JUCE tree, licenses and build instructions. Validate the extracted ZIP and SHA-256. Do not overwrite existing release assets.
5. Publish the release and checksum. Re-download and compare to the local artifact. Report the repository and release URLs and any missing verification. If the destination, permissions or source scope change, stop for confirmation.
