DeskTwin for Pro Tools (AAX), Audient ASP8024-HE edition
=======================================================

One universal plug-in for both kinds of Mac: Apple Silicon (M1 and later) and Intel.

Install
  Copy "DeskTwin.aaxplugin" to:
    /Library/Application Support/Avid/Audio/Plug-Ins/
  Then run once in Terminal:
    sudo xattr -cr "/Library/Application Support/Avid/Audio/Plug-Ins/DeskTwin.aaxplugin"

Important: Pro Tools only loads AAX plug-ins signed with PACE's tools.
  - Until it's signed, it loads in "Pro Tools Developer" (free from Avid's developer program),
    not in the regular Pro Tools.
  - To sign it: get approved by Avid (email devauth@avid.com), receive PACE's signing tools and
    licence, then run sign-aax.sh (included) on your Mac. After that it loads in regular Pro Tools.

Use: insert DeskTwin on each track you record from the Audient (first insert slot). It starts set to the ASP8024-HE (48 channels); change it on the CONSOLE page if needed.
Help: bencloudsolutions@gmail.com
