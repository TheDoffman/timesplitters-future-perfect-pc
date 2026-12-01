Launcher 1.8.3 makes offline setup clearer and checks that the installed game is still present before setup finishes.

## What changed

### Know which game version will launch while offline
**Before:** After importing game data while offline, the completion card could say the game was ready without identifying an older installed version. This could make an update that had not downloaded appear ready to play.
**Now:** The card names the version already installed. Play installed launches that version, and the message explains that updates require a separate download from Home when you are online.

### Keep setup accurate if game files are missing
**Before:** A completion card could retain an earlier ready state after the game runtime was removed or became unavailable.
**Now:** Setup checks the actual launch files before showing readiness and again before Play installed, Finish or Show me around. If those files are missing, it returns to the installation step and keeps setup unfinished.

## How to update

Let the launcher install its normal startup update, or download the package for your platform from this release. Close the launcher before manually replacing its files. Keep your existing game installation, Data, Maps, Saves, Settings, Music and Textures.

Game updates remain separate. Select Preview > MapMaker to receive the current MapMaker test build; this launcher update does not automatically install a game or switch your chosen track.

## Known issues and compatibility

Launcher packages are provided for Windows x64, Apple Silicon Mac, Linux x64 and Linux ARM64. The launcher requires a separately installed compatible game and your supported original Xbox game data. An ARM64 Linux launcher does not make an x64 game run on ARM64; the MapMaker game Preview remains Windows x64, Mac ARM64 and Linux x64.

Existing platform requirements and save formats are unchanged. Mac applications retain ad-hoc signing and are not notarized; macOS may require the existing Open Anyway procedure. This release does not establish full game, controller, Steam Deck or clean-machine acceptance.
