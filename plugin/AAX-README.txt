DeskTwin for Pro Tools (AAX)
============================

Mac/      DeskTwin.aaxplugin for Pro Tools on Mac (one file for Apple Silicon and Intel)
Windows/  DeskTwin.aaxplugin for Pro Tools on Windows (64-bit)

Install: copy the DeskTwin.aaxplugin for your computer to
  Mac:      /Library/Application Support/Avid/Audio/Plug-Ins/
  Windows:  C:\Program Files\Common Files\Avid\Audio\Plug-Ins\
then restart Pro Tools. The first time you open DeskTwin, pick your console on the CONSOLE page.

Important: Pro Tools only loads AAX plug-ins signed with PACE's tools.
  Until it's signed, it loads only in "Pro Tools Developer" (free from Avid's developer program).

How to sign it (once per release; developer only)
  1. Get approved: email devauth@avid.com, subject "PACE AAX Code Signing Tools Request".
  2. Plug in your iLok, open iLok License Manager and sign in with your ilok.com account.
  3. From PACE's welcome email / PACE Central: install Eden Tools (wraptool) and note your
     PACE account name and DeskTwin's WCGUID.
  4. Mac (sign the Mac one on a Mac): open Terminal in this folder and run
       PACE_ACCOUNT=your_account PACE_WCGUID=your-wcguid ./sign-aax.sh Mac/DeskTwin.aaxplugin
     Windows (sign the Windows one on Windows): in a Command Prompt run
       wraptool sign --verbose --account your_account --wcguid your-wcguid --in Windows\DeskTwin.aaxplugin --out Windows\DeskTwin.aaxplugin
     wraptool asks for your iLok password in that window and ends by saying it signed.
     (Check the flags against the PACE documentation that comes with wraptool.)
  5. Install as above and open Pro Tools.

Help: bencloudsolutions@gmail.com
