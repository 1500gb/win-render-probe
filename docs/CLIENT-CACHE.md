# Client cache contract (workflow side)

The test scripts can reuse an already-extracted client instead of downloading
2.0 GB from dosya.co and unpacking 3.2 GB on every run. The script half is in
place; this file is the exact workflow half.

## What the script does now

- Before downloading, it looks for the marker `C:\client\.client-ready`.
- Marker present: it logs `client restored from cache: skipping download,
  archive checks and extract` and goes straight on to the patch/pack steps.
- Marker absent: it downloads (mirror first if `mirror.txt` names one, then the
  `client_url` input), verifies size and 7z magic, extracts into `C:\client`,
  then writes the marker.
- Every run logs `mirror configured: none|<url>` and
  `download finished in Ns source=mirror|primary url=...`, so a cached run and
  a downloading run are distinguishable from the report alone.

## What the workflow needs (tester owns these files)

Add one step to each of `items-test.yml`, `basics-ui.yml`, `combat.yml`,
`social.yml`, `client.yml`, after the checkout and before the step that runs
the PowerShell script:

```yaml
      - name: Restore extracted client
        uses: actions/cache@v4
        with:
          path: C:\client
          key: owsap-client-windows-6-4-2-v1
          restore-keys: |
            owsap-client-windows-6-4-2-
            owsap-client-windows-
```

- Path: `C:\client` - the whole extracted tree, marker included. Caching the
  archive instead would still pay the extraction every run.
- Key: `owsap-client-windows-6-4-2-v1`. Bump `v1` to `v2` whenever the client
  archive or the pack pair changes, so a stale tree can never be restored.
- Restore-keys: the two prefixes above. `actions/cache` falls back to the newest
  entry matching a prefix, so a key bump still gets a partial hit rather than a
  cold download.

## Things to watch on the first cached run

- The cache is saved at the end of the job, on a miss. The run that populates it
  still downloads and extracts; the next one restores.
- The restored tree carries whatever the previous run patched. The patch and
  pack steps re-run on top of it by design; if a cached run's pack or login
  step starts behaving differently from a cold run, bump the key version and
  report it rather than leaving it cached.
- Repo cache budget is 10 GB. One entry at ~3.5 GB is fine; do not leave several
  versions alive at once.
