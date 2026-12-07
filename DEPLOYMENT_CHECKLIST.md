# BR-DRUM v0.1.0 Deployment Checklist

## Pre-Deployment Verification

### Build Verification
- [x] Core library builds successfully
- [x] LV2 plugin compiles without errors
- [x] Standalone utility runs correctly
- [x] All tests pass (ctest)

### Release Package Verification
- [x] Tarball created (br-drum-v0.1.0-linux-x86_64.tar.gz)
- [x] Zip archive created (br-drum-v0.1.0-linux-x86_64.zip)
- [x] Source archives created (tar.gz + zip)
- [x] Checksums generated and verified
- [x] Release notes written

### Component Verification
- [x] LV2 plugin loads in test environment
- [x] Standalone utility renders WAV files
- [x] Acoustic samples play correctly
- [x] Kit definitions are valid JSON
- [x] Documentation is complete

## Deployment Steps

### 1. Commit Changes to Git
```bash
cd /home/julesd/Work/BR-Drum

# Add all new files
git add .github/
git add tools/build_release.sh
git add tools/sample_downloader/
git add platforms/fm1/web_installer/
git add assets/kits/acoustic_basic.json
git add assets/samples/acoustic_kit/
git add docs/INSTALLATION.md
git add docs/QUICKSTART.md
git add docs/SAMPLE_LICENSES.md
git add docs/SAMPLE_CREDITS.md
git add release/
git add PHASE5_PHASE6_COMPLETION.md
git add FINAL_SUMMARY.md

# Commit with descriptive message
git commit -m "Phase 5 & 6: Complete release infrastructure, FM-1 installer, and acoustic samples

- Add GitHub Actions workflow for automated releases
- Create release build script with checksums
- Implement FM-1 web installer with WebMIDI support
- Integrate acoustic drum kit (10 samples)
- Add comprehensive documentation (installation, quickstart, licenses)
- Generate complete release package with archives and checksums

Deliverables:
- GitHub Releases infrastructure
- FM-1 Web installer
- Acoustic kit samples
- Documentation suite

Ready for v0.1.0 release."
```

### 2. Create and Push Git Tag
```bash
# Create annotated tag
git tag -a v0.1.0 -m "BR-DRUM v0.1.0 - Initial Release

First public release of BR-DRUM cross-platform drum machine.

Features:
- LV2 plugin for Linux DAWs
- Standalone command-line utility
- Acoustic drum kit with PCM samples
- FM-1 web installer (firmware pending)
- Comprehensive documentation

Platforms:
- Linux x86-64 (pre-built binaries)
- Linux AArch64 (build from source)
- Zynthian (manual setup)
- M-VAVE FM-1 (web installer ready)

See RELEASE_NOTES_v0.1.0.md for details."

# Push tag to GitHub
git push origin v0.1.0
```

### 3. Push Master Branch
```bash
git push origin master
```

### 4. Create GitHub Release

**Option A: Automatic (via GitHub Actions)**
- The workflow will automatically trigger when the tag is pushed
- Monitor the Actions tab in GitHub
- Verify all artifacts are uploaded

**Option B: Manual Creation**
1. Go to https://github.com/julesdg6/br-drum/releases/new
2. Choose tag: v0.1.0
3. Release title: "BR-DRUM v0.1.0"
4. Copy content from `release/RELEASE_NOTES_v0.1.0.md`
5. Upload artifacts:
   - br-drum-v0.1.0-linux-x86_64.tar.gz
   - br-drum-v0.1.0-linux-x86_64.zip
   - br-drum-v0.1.0-source.tar.gz
   - br-drum-v0.1.0-source.zip
   - br-drum-v0.1.0-linux-x86_64-checksums.txt
6. Mark as latest release
7. Click "Publish release"

### 5. Verify Release
- [ ] Release page is publicly accessible
- [ ] All artifacts are downloadable
- [ ] Checksums match downloaded files
- [ ] Release notes display correctly
- [ ] Tag appears in repository

## Post-Deployment Tasks

### Documentation Updates
- [ ] Update main README.md with release information
- [ ] Add installation instructions to website (if applicable)
- [ ] Update any external documentation links

### Community Announcement
- [ ] Announce release on relevant forums/channels
- [ ] Share on social media (if applicable)
- [ ] Notify contributors and stakeholders

### Monitoring
- [ ] Monitor GitHub issues for bug reports
- [ ] Check download statistics
- [ ] Gather user feedback
- [ ] Plan next release cycle

## Known Issues & Limitations

### Current Release
1. FM-1 firmware not included (requires Dinghy integration)
2. Acoustic samples are synthesized placeholders
3. AArch64 builds must be compiled from source
4. Zynthian integration requires manual setup

### Future Releases
1. Real CC0 acoustic recordings
2. FM-1 firmware with automated build
3. Pre-built AArch64 packages
4. Zynthian automated packaging
5. GUI for parameter editing

## Support Information

### Documentation Location
- Installation: `docs/INSTALLATION.md`
- Quick Start: `docs/QUICKSTART.md`
- Sample Licenses: `docs/SAMPLE_LICENSES.md`
- API Reference: `docs/` directory

### Getting Help
- GitHub Issues: https://github.com/julesdg6/br-drum/issues
- Documentation: See `docs/` directory
- Source Code: https://github.com/julesdg6/br-drum

## Success Criteria

✅ All deliverables completed
✅ Release package tested and verified
✅ Documentation complete and accurate
✅ Checksums generated and valid
✅ Ready for public release

---

**Checklist Version:** 1.0  
**Release Version:** v0.1.0  
**Date:** December 7, 2026  
**Status:** ✅ READY FOR DEPLOYMENT
