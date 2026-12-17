DeskTwin for Pro Tools (AAX), Audient ASP8024-HE edition
=======================================================

One universal plug-in for both kinds of Mac: Apple Silicon (M1 and later) and Intel.

Install
  Copy "DeskTwin.aaxplugin" to:
    /Library/Application Support/Avid/Audio/Plug-Ins/
  Then run once in Terminal:
    sudo xattr -cr "/Library/Application Support/Avid/Audio/Plug-Ins/DeskTwin.aaxplugin"

Important: Pro Tools only loads AAX plug-ins signed with PACE's tools.
  Until it's signed, it loads only in "Pro Tools Developer" (free from Avid's developer program).

How to sign it (once per release)
  1. Get approved: email devauth@avid.com, subject "PACE AAX Code Signing Tools Request".
  2. Plug in your iLok, open iLok License Manager and sign in with your ilok.com account.
  3. From PACE's welcome email / PACE Central: install Eden Tools (wraptool) and note your
     PACE account name and DeskTwin's WCGUID.
  4. On a Mac with the iLok plugged in, open Terminal in this folder and run:
       PACE_ACCOUNT=your_account PACE_WCGUID=your-wcguid ./sign-aax.sh DeskTwin.aaxplugin
     It asks for your iLok password in Terminal and ends with "Signed."
     (No Mac? Ask PACE about iLok Cloud signing so it can be done in the GitHub build.)
  5. Install as above and open Pro Tools.

Use: insert DeskTwin on each track you record from the Audient (first insert slot). It starts set to the ASP8024-HE (48 channels); change it on the CONSOLE page if needed.
Help: bencloudsolutions@gmail.com
