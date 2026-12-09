#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
# SPDX-License-Identifier: GPL-3.0-or-later

# Publish dist/ (from scripts/make-release-artifacts.sh) as the release for a
# tag, on whichever host is running the CI job:
#
#   GitLab   CI_JOB_TOKEN: files go to the project's generic package registry,
#            and the release links to them (Releases API).
#   GitHub   GITHUB_SERVER_URL is github.com: `gh release` with GH_TOKEN.
#   Gitea    other GITHUB_SERVER_URL (Gitea Actions): the Gitea API with
#            GITEA_TOKEN or GITHUB_TOKEN, release attachments.
#
#   scripts/publish-release.sh v0.0.1
#
# Re-running for a tag that already has a release adds or replaces the files.
# The release body is dist/RELEASE-NOTES.md. A -suffix (v0.0.2-rc1) marks a
# prerelease where the host supports it. Needs curl and python3 (and gh on GitHub).
set -euo pipefail
cd "$(dirname "$0")/.."

TAG=${1:?usage: publish-release.sh <tag>}
VERSION=${TAG#v}
NOTES=dist/RELEASE-NOTES.md
[[ -s "$NOTES" ]] || { echo "error: no $NOTES; run scripts/make-release-artifacts.sh $TAG first" >&2; exit 1; }
FILES=()
while IFS= read -r f; do FILES+=("$f"); done < <(find dist -maxdepth 1 -type f ! -name RELEASE-NOTES.md | sort)
prerelease=false
[[ "$VERSION" == *-* ]] && prerelease=true

# JSON from arguments, without needing jq: json key=value ... (values are strings; "true"/"false" stay booleans).
json() {
  python3 - "$@" <<'PY'
import json, sys
out = {}
for arg in sys.argv[1:]:
    k, v = arg.split("=", 1)
    if v.startswith("@"):
        v = open(v[1:]).read()
    out[k] = {"true": True, "false": False}.get(v, v)
print(json.dumps(out))
PY
}
# One field of a JSON object on stdin; empty if there's no (valid) JSON, e.g. after a 404.
field() {
  python3 -c "import json,sys
try: print(json.load(sys.stdin).get('$1', ''))
except ValueError: print('')"
}

publish_gitlab() {
  local api="$CI_API_V4_URL/projects/$CI_PROJECT_ID"
  local pkg="$api/packages/generic/pog/$VERSION"
  local links=()
  for f in "${FILES[@]}"; do
    local name
    name="$(basename "$f")"
    echo "Uploading $name"
    curl -fsS --retry 3 -H "JOB-TOKEN: $CI_JOB_TOKEN" --upload-file "$f" "$pkg/$name" >/dev/null
    links+=("{\"name\":\"$name\",\"url\":\"$pkg/$name\",\"link_type\":\"package\"}")
  done
  local assets
  assets="{\"links\":[$(IFS=,; echo "${links[*]}")]}"
  local body
  body="$(python3 - "$TAG" "$NOTES" "$assets" <<'PY'
import json, sys
tag, notes, assets = sys.argv[1], open(sys.argv[2]).read(), json.loads(sys.argv[3])
print(json.dumps({"tag_name": tag, "name": tag, "description": notes, "assets": assets}))
PY
)"
  local code
  code="$(curl -sS -o /tmp/release.json -w '%{http_code}' -H "JOB-TOKEN: $CI_JOB_TOKEN" \
    -H 'Content-Type: application/json' -d "$body" "$api/releases")"
  if [[ "$code" == 201 ]]; then
    echo "Created the GitLab release $TAG."
  elif [[ "$code" == 409 ]]; then
    echo "The release $TAG exists already; the files were uploaded to the package registry again."
  else
    echo "error: GitLab release API answered $code:" >&2; cat /tmp/release.json >&2; exit 1
  fi
}

publish_github() {
  local flag=()
  $prerelease && flag=(--prerelease)
  if gh release view "$TAG" >/dev/null 2>&1; then
    gh release upload "$TAG" "${FILES[@]}" --clobber
  else
    gh release create "$TAG" --title "$TAG" --notes-file "$NOTES" "${flag[@]}" "${FILES[@]}"
  fi
}

publish_gitea() {
  local token="${GITEA_TOKEN:-${GITHUB_TOKEN:?need GITEA_TOKEN or GITHUB_TOKEN}}"
  local api="$GITHUB_SERVER_URL/api/v1/repos/$GITHUB_REPOSITORY"
  local auth=(-H "Authorization: token $token")
  local id
  id="$(curl -fsS "${auth[@]}" "$api/releases/tags/$TAG" 2>/dev/null | field id || true)"
  if [[ -z "$id" ]]; then
    id="$(curl -fsS "${auth[@]}" -H 'Content-Type: application/json' \
      -d "$(json tag_name="$TAG" name="$TAG" body=@"$NOTES" prerelease="$prerelease")" "$api/releases" | field id)"
    echo "Created the Gitea release $TAG (id $id)."
  fi
  # Replace files of the same name, then attach.
  local existing
  existing="$(curl -fsS "${auth[@]}" "$api/releases/$id/assets")"
  for f in "${FILES[@]}"; do
    local name old
    name="$(basename "$f")"
    old="$(python3 -c "import json,sys; print(next((a['id'] for a in json.loads(sys.argv[1]) if a['name']==sys.argv[2]), ''))" \
      "$existing" "$name")"
    [[ -n "$old" ]] && curl -fsS -X DELETE "${auth[@]}" "$api/releases/$id/assets/$old" >/dev/null
    echo "Attaching $name"
    curl -fsS "${auth[@]}" -F "attachment=@$f" "$api/releases/$id/assets?name=$name" >/dev/null
  done
}

if [[ -n "${CI_JOB_TOKEN:-}" && -n "${CI_API_V4_URL:-}" ]]; then
  publish_gitlab
elif [[ "${GITHUB_SERVER_URL:-}" == "https://github.com" ]]; then
  publish_github
elif [[ -n "${GITHUB_SERVER_URL:-}" ]]; then
  publish_gitea
else
  echo "error: not running in GitLab CI, GitHub Actions or Gitea Actions; nothing to publish to." >&2
  echo "       (dist/ is ready; attach its files to a release by hand if needed.)" >&2
  exit 1
fi
