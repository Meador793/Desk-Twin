#!/bin/bash
# Signs DeskTwin's AAX with PACE's wraptool so the regular (retail) Pro Tools will load it.
# You need, once: Avid developer approval (devauth@avid.com), PACE's Eden signing tools (wraptool)
# installed on this Mac, and an iLok with the signing licence Avid/PACE assign to you.
# Check the flags against the PACE documentation that comes with wraptool.
#   PACE_ACCOUNT=you PACE_WCGUID=XXXXXXXX-... ./sign-aax.sh "DeskTwin.aaxplugin"
set -euo pipefail
: "${PACE_ACCOUNT:?set PACE_ACCOUNT to your PACE account name}"
: "${PACE_WCGUID:?set PACE_WCGUID to the wrap configuration GUID PACE gives you}"
IN="${1:-DeskTwin.aaxplugin}"
wraptool sign --verbose --account "$PACE_ACCOUNT" ${PACE_PASSWORD:+--password "$PACE_PASSWORD"} \
  --wcguid "$PACE_WCGUID" ${SIGN_ID:+--signid "$SIGN_ID"} --in "$IN" --out "$IN"
wraptool verify --verbose --in "$IN"
echo "Signed. Copy it to /Library/Application Support/Avid/Audio/Plug-Ins/ and restart Pro Tools."
