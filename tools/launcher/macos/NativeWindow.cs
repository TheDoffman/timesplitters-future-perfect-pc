using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Threading;
using System.Threading.Tasks;
using Avalonia;
using Avalonia.Controls;
using Avalonia.Layout;
using Avalonia.Markup.Xaml;
using Avalonia.Media;
using Avalonia.Media.Imaging;
using Avalonia.Platform.Storage;
using Avalonia.Threading;
namespace TimeSplitters.Launcher
{
    public sealed partial class NativeWindow:Window
    {
#if LINUX
        DeckControls deckControls;
        internal bool HandheldActive=>deckControls!=null;
        internal string HandheldInputHint=>deckControls?.InputHint;
        internal void ShowHandheldHelp(){deckControls?.Help();}
        internal Task<string> PickHandheldFolder(string title)=>deckControls.PickFolder(title);
#endif
        readonly string root;readonly bool render;readonly string[] args;
        readonly ReleaseClient client=new ReleaseClient();
        CancellationTokenSource operation;Release latest;bool busy,gameRunning,checking;int checkRevision;SettingsPage settings;SavesPage savesPage;
        readonly CancellationTokenSource lifetime=new CancellationTokenSource();
        readonly ReleaseCheckSchedule releaseChecks=new ReleaseCheckSchedule();
        FileStream installationLock;DispatcherTimer issuesTimer,releaseTimer;NativeNews newsPage;
        public NativeWindow():this(Program.Root??AppContext.BaseDirectory,Program.Arguments??Array.Empty<string>()) { }
        public NativeWindow(string root,string[] args)
        {
            appearanceOffline=OfflineSession.Enabled;this.root=root;this.args=args;render=args.Any(a=>a.StartsWith("--render-"));
            AvaloniaXamlLoader.Load(this);NativeApplication.ApplyWindowIcon(this);Artwork();
            Find<ContentControl>("GameChannelPickerHost").Content=channelPicker.View;
            channelPicker.SetReleases(Array.Empty<Release>(),GameChannels.Read(root),GameChannels.ReadPreviewTrack(root));
            Label("LauncherVersionLabel","LAUNCHER "+LauncherVersion.Value+"  /  "+LauncherPlatform.HostName+(LocalReleaseSource.Active?"  /  TEST-ONLY LOCAL RELEASE SOURCE":""));
            textureUpdatesState=new TextureUpdateCheck(root);textureUpdatesState.Changed+=()=>Ui.Post(TextureCheckChanged);
            Click("HomeNav",()=>Page("CommandCenter"));Click("SettingsNav",ShowSettings);Click("NewsNav",()=>Run(News));
            Click("RepairNav",()=>Maintenance());Click("SupportNav",()=>NativeHost.Open("https://github.com/"+ReleaseClient.Repository+"/issues"));
            Click("DiscordNav",()=>NativeHost.Open(ReleaseClient.DiscordInvite));
            Click("JoinDiscordButton",()=>NativeHost.Open(ReleaseClient.DiscordInvite));
            Click("SavesNav",ShowSaves);Click("LogsButton",()=>OpenFolder("logs"));
            Click("OpenDataButton",()=>OpenFolder(LauncherPlatform.Data(root)));
#if MACOS
            if(!LauncherPlatform.Checkout(root)) {
                var folders=Find<Button>("OpenDataButton").Parent as Panel;
                if(folders!=null)folders.Children.Add(Button("Game storage…",()=>{
                    if(busy||gameRunning){Status("Close the game and wait for the current operation before changing storage.");return;}
                    var desktop=(Avalonia.Controls.ApplicationLifetimes.IClassicDesktopStyleApplicationLifetime)Application.Current.ApplicationLifetime;
                    var window=new NativeStorageWindow(Program.InstallRoot??root,root,new[]{"--choose-storage"});
                    desktop.MainWindow=window;window.Show();Close();
                }));
            }
#endif
            Click("CheckButton",()=>Run(Check));Click("UpdateButton",()=>Run(()=>Install(latest)));Click("PlayButton",()=>Run(Play));
            Click("ImportButton",()=>Run(()=>Import(false)));Click("FolderButton",()=>Run(()=>Import(true)));
            Click("ReleaseNotesButton",()=>Run(News));Click("GameVersionsButton",()=>Run(Versions));
            Click("RollbackButton",()=>Run(Rollback));Click("PauseDownloadButton",()=>operation?.Cancel());
            if(render)SetChannels(new[]{new Release {Tag="v0.4.0-story-coop.1",Channel="story-coop",ChannelName="Story Co-op Preview"}},"story-coop");
            else SetChannels(Array.Empty<Release>(),GameChannels.Read(root));
            channelPicker.Changed+=()=>{if(render)return;GameChannels.Save(root,SelectedGameChannel,channelPicker.LastPreview);Run(Check);};
            appearance=new NativeAppearance(this);NativeApplication.FitLauncher(this);appearance.Remember();
#if LINUX
            if(LinuxHandheld.Profile.Enabled&&!render)deckControls=new DeckControls(this,root,()=>appearance.HandheldScope,()=>!gameRunning,()=>appearance.HandheldBack());
#endif
            Opened+=async(s,e)=>{try{
                if(args.Contains("--test-session")){await TestSession();return;}
                if(render){Refresh();await Render();return;}
                Directory.CreateDirectory(Core.PathIn(root,".launcher"));installationLock=new FileStream(Core.PathIn(root,LauncherPlatform.LockFile),FileMode.OpenOrCreate,FileAccess.ReadWrite,FileShare.None);
                Core.RecoverLauncher(root);Core.Recover(root);TexturePack.Recover(root);Core.CleanupGameAfterStartup(root);string recovered=null;try{recovered=GameSessions.Recover(root);}catch(Exception ex){LauncherLog.Write(root,"Session recovery deferred: "+ex.GetType().Name);}Refresh();if(recovered!=null)Maintenance(true);SelfUpdate.CleanupAfterStartup(root);
                foreach(var name in new[]{".launcher/mac-self-helper",".launcher/mac-update-helper"})try{File.Delete(Core.PathIn(root,name));}catch(IOException){}
                await textureUpdatesState.StartAfter(Check());
                if(closed)return;
                string result=Core.PathIn(root,".launcher/last-result.txt");if(File.Exists(result)){Status(File.ReadAllText(result));File.Delete(result);}
                releaseTimer=new DispatcherTimer{Interval=ReleaseCheckSchedule.WakeInterval};releaseTimer.Tick+=async(a,b)=>await Check(true);releaseTimer.Start();
                issuesTimer=new DispatcherTimer{Interval=TimeSpan.FromMinutes(5)};issuesTimer.Tick+=(a,b)=>{if(Find<ContentControl>("NewsHost").IsVisible && WindowState!=WindowState.Minimized && !busy)Run(()=>newsPage.RefreshIssues());};issuesTimer.Start();
            }catch(Exception ex){if(render){Console.Error.WriteLine(ex);((Avalonia.Controls.ApplicationLifetimes.IClassicDesktopStyleApplicationLifetime)Application.Current.ApplicationLifetime).Shutdown(1);return;}Status(ex.Message);if(installationLock==null)IsEnabled=false;}};
            Activated+=(s,e)=>{Run(()=>Check(true));if(newsPage!=null&&Find<Control>("NewsHost").IsVisible&&!busy)Run(newsPage.RefreshIssuesIfDue);};
            Closing+=(s,e)=>{if(!NativeStartup.HandingOff && (busy || gameRunning)){e.Cancel=true;Status("Wait for the operation or game to finish before closing the launcher.");}};
            Closed+=(s,e)=>{closed=true;releaseChecks.Stop();releaseTimer?.Stop();lifetime.Cancel();textureUpdatesState.Dispose();consolePage?.Dispose();issuesTimer?.Stop();newsPage?.Dispose();operation?.Cancel();installationLock?.Dispose();client.Dispose();};
        }
        T Find<T>(string name) where T:Control { return this.FindControl<T>(name)??throw new InvalidOperationException("Missing launcher control: "+name); }
        void Click(string name,Action action){Find<Button>(name).Click+=(s,e)=>{try{action();}catch(Exception ex){Status(ex.Message);}};}
        void Label(string name,string value){Find<TextBlock>(name).Text=value;}
        void Status(string message){Label("StatusText",LocalReleaseSource.Decorate(message));if(!render)LauncherLog.Write(root,message);appearance?.Refresh();}
        internal bool GameRunning { get { return gameRunning; } }
        internal bool AppearanceGameRunning {get{return gameRunning||Core.GameRunning(root);}}
        internal void AppearanceRefreshPlayAvailability(bool running){
            bool installed=File.Exists(Core.PathIn(root,LauncherPlatform.GamePath(root)));
            bool data=File.Exists(Core.PathIn(root,LauncherPlatform.Data(root)+"/default.xbe"));
            Find<Button>("PlayButton").IsEnabled=(installed&&data||render)&&!busy&&!running;
        }
        readonly GameChannelPickerPage channelPicker=new GameChannelPickerPage();
        string SelectedGameChannel=>channelPicker.Selected;
        bool Preview=>SelectedGameChannel!="stable";
        void SetChannels(Release[] releases,string selected)
        {appearanceCatalog=releases;channelPicker.SetReleases(releases,selected);appearance?.Refresh();}
        TextureUpdateCheck textureUpdatesState;bool closed;
        void TextureCheckChanged(){if(closed)return;var label=Find<TextBlock>("TextureUpdateStatus");label.Text=textureUpdatesState.Status;ToolTip.SetTip(label,textureUpdatesState.Details);label.IsVisible=label.Text.Length>0;settings?.RefreshTextureCheck();}
        ConsolePage consolePage;
        void ShowConsole(){Maintenance();maintenance.SelectConsole();}
        void Page(string name){
            if(name!="SettingsHost"&&settings!=null)settings.DismissPrompt();
            foreach(var pair in new[]{("HomeNav","CommandCenter"),("NewsNav","NewsHost"),("SettingsNav","SettingsHost"),("RepairNav","MaintenanceHost"),("SavesNav","SavesHost")}){var nav=Find<Button>(pair.Item1);nav.Background=Brush.Parse(name==pair.Item2?"#1D3A55":"Transparent");nav.Foreground=Brush.Parse(name==pair.Item2?"#65C7FF":"#DFE9F2");}
            foreach(var p in new[]{"CommandCenter","NewsHost","SettingsHost","MaintenanceHost","VersionsHost","SavesHost"})Find<Control>(p).IsVisible=p==name;appearance?.Page(name);}
        void OpenFolder(string name){var path=Core.PathIn(root,name);if(!Directory.Exists(path)){Status("This folder has not been created yet.");return;}NativeHost.Open(path);}
        // macOS removal adapter for imported music: the user's Trash, under a free name.
        static void MoveToTrash(string path)
        {
            string trash=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile),".Trash");Directory.CreateDirectory(trash);
            string stem=Path.GetFileNameWithoutExtension(path),extension=Path.GetExtension(path),target=Path.Combine(trash,stem+extension);
            for(int n=2;File.Exists(target)||Directory.Exists(target);n++)target=Path.Combine(trash,stem+" "+n+extension);
            File.Move(path,target);
        }
        void Artwork()
        {
            foreach(var pair in new[]{("HeroPhoto","launcher-banner.png"),("HeroBackdrop","launcher-backdrop.png"),("HeroTitle","launcher-logo.png"),("SidebarLogo","launcher-logo.png"),("SidebarSubtitle","launcher-logo.png")}){
                using(var stream=typeof(NativeWindow).Assembly.GetManifestResourceStream(pair.Item2))if(stream!=null){var image=this.FindControl<Image>(pair.Item1);if(image!=null){image.Source=pair.Item1=="SidebarSubtitle"?new CroppedBitmap(new Bitmap(stream),new PixelRect(263,150,228,22)):new Bitmap(stream);image.IsVisible=true;}}}
            bool banner=Find<Image>("HeroPhoto").Source!=null;Find<Control>("HeroBanner").IsVisible=banner;Find<Control>("HeroFallback").IsVisible=!banner;
            bool logo=Find<Image>("HeroTitle").Source!=null;Find<Control>("HeroTitleFallback").IsVisible=!logo;
            Find<Control>("SidebarBrand").IsVisible=logo;var fallback=this.FindControl<Control>("SidebarBrandFallback");if(fallback!=null)fallback.IsVisible=!logo;
        }
        void Refresh()
        {
            foreach(var name in new[]{"HomeNav","NewsNav","RepairNav","SettingsNav","SavesNav"})Find<Button>(name).IsEnabled=!busy;
            bool installed=File.Exists(Core.PathIn(root,LauncherPlatform.GamePath(root)));
            bool data=File.Exists(Core.PathIn(root,LauncherPlatform.Data(root)+"/default.xbe"));
            Label("InstalledLabel",render?"LOCAL BUILD":NativeHost.Version(root));
            Label("ReadyTitle",gameRunning?"Game running":installed||render?(data||render?"Ready to play":"Set up game data"):"Install game");
            Label("ReadyDescription",gameRunning?"The launcher will return when the game closes.":installed||render?"Your "+LauncherPlatform.HostName+" game is ready. Adjust settings before you play.":"Install a "+LauncherPlatform.HostName+" release, then import your US Xbox game data.");
            AppearanceRefreshPlayAvailability(AppearanceGameRunning);
            try{Find<Button>("UpdateButton").IsEnabled=!busy&&!AppearanceGameRunning&&!appearanceOffline&&!LauncherPlatform.Checkout(root)&&GameChannels.CanInstall(latest,Core.InstalledVersion(root));}catch(Exception){Find<Button>("UpdateButton").IsEnabled=false;}
            Label("DataLabel",data||render?"✓  Game data installed":"○  ISO required");
            Label("GameDataHint",data?"Your local game files are kept between updates.":"Import your supported US Xbox ISO or extracted game folder.");
            Find<Control>("ImportActions").IsVisible=!data&&!render;Find<Button>("OpenDataButton").IsVisible=data||render;Find<Expander>("GameDataExpander").IsExpanded=!data&&!render;
            Find<Button>("ImportButton").IsEnabled=!busy;Find<Button>("FolderButton").IsEnabled=!busy;
            channelPicker.SetEnabled(!busy&&!gameRunning&&!checking);
            Find<Button>("CheckButton").IsEnabled=!busy&&!checking;
            if(!render)Find<Button>("UpdateButton").IsEnabled=!busy&&!checking&&!gameRunning&&!LauncherPlatform.Checkout(root)&&GameChannels.CanInstall(latest,Core.InstalledVersion(root));
            Find<Button>("RollbackButton").IsEnabled=!busy&&!gameRunning&&!LauncherPlatform.Checkout(root)&&Core.CanRollback(root);
            Label("ChannelBadge", Preview?"\u25cf  PREVIEW CHANNEL":"\u25cf  STABLE CHANNEL");
            appearance?.Refresh();
            if(render){Label("ReleaseTitle",LauncherPlatform.HostName+" launcher");Label("ReleaseDescription","Preview layout · "+LauncherPlatform.HostName+" releases appear here when published.");Label("UpdateStateLabel",LauncherPlatform.HostName+" PREVIEW");Status("Preview only · no game launched, network requests or personal files changed.");}
        }
        async void Run(Func<Task> action){try{await action();}catch(OperationCanceledException){Status("Download paused. Choose Install release to resume.");}catch(Exception e){Status(e.Message);await MessageDialog("TimeSplitters",e.Message,false).ShowDialog(this);}}
        bool appearanceOffline;
        async Task Check() { await Check(false); }
        async Task Check(bool automatic)
        {
            if(OfflineSession.Enabled){appearanceOffline=true;if(!automatic&&!closed){Status("Offline mode · installed games are available. Restart the launcher to check for updates.");Refresh();}return;}
            if(!releaseChecks.TryBegin(automatic,!render&&!closed&&!busy&&!checking&&(!automatic||!AppearanceGameRunning)))return;
            checking=true;int revision=++checkRevision;string channel=SelectedGameChannel;
            try {
            if(!automatic){latest=null;Label("ReleaseTitle","Checking for updates…");GameUpdateNotice.Publish(root,null,channel);}
            Refresh();
            using(var timeout=CancellationTokenSource.CreateLinkedTokenSource(lifetime.Token)){timeout.CancelAfter(TimeSpan.FromSeconds(8));try{
                var catalog=await client.ReadGameCatalog(timeout.Token);if(closed||lifetime.IsCancellationRequested||revision!=checkRevision)return;appearanceOffline=false;SetChannels(catalog,channel);latest=GameChannels.Select(catalog,channel);
                GameUpdateNotice.Publish(root,latest,channel);
                Label("ReleaseTitle",latest==null?"No "+LauncherPlatform.HostName+" release available":"Available: "+latest.Tag);
                Label("ReleaseDescription",latest==null?"No compatible "+LauncherPlatform.HostName+" package is published on this channel. Your local build remains available.":ReleaseNews.Availability(Core.InstalledVersion(root),latest,false));
                bool newer=GameChannels.CanInstall(latest,Core.InstalledVersion(root));
                Find<Button>("UpdateButton").IsEnabled=newer&&!LauncherPlatform.Checkout(root)&&!gameRunning;
                Find<Button>("UpdateButton").Content=latest!=null && latest.Channel!=GameChannels.Installed(root)?"Switch game channel":String.IsNullOrEmpty(Core.InstalledVersion(root))?"Install release":"Update release";
                Label("UpdateStateLabel",latest==null?LauncherPlatform.HostName:"CHECKED");
                Status(LauncherPlatform.Checkout(root)?"Development build · published updates install into a separate portable installation.":"Update check complete.");
            }catch(Exception e){if(!closed&&!lifetime.IsCancellationRequested){appearanceOffline=true;if(automatic)LauncherLog.Write(root,"Automatic release check deferred: "+e.GetType().Name);else{latest=null;Label("ReleaseTitle","Couldn't check updates");Label("ReleaseDescription","Your installed game remains available. "+e.Message);}}}}
            } finally {checking=false;releaseChecks.Complete();if(!closed)Refresh();}
        }
        async Task Play()
        {
            if(busy||gameRunning)return;
            Core.Require(!Core.GameRunning(root),"Close the running game before starting another session.");
            await Task.Run(()=>{NativeHost.CheckData(root);NativeHost.CheckBuild(root,GameSettings.Load(root,null).Renderer);});
            Core.Require(!Core.GameRunning(root),"The game is already running.");
            NativeHost.Prepare(root);var info=GameSettings.StartInfo(root);
            await MonitorGame(info,root);
        }
        bool lastWindowObserved;
        async Task<int> MonitorGame(ProcessStartInfo info,string sessionRoot)
        {
            string previous=CrashReports.Latest(sessionRoot);string id=null;try{id=GameSessions.Begin(sessionRoot,DateTime.UtcNow.ToString("yyyyMMdd-HHmmss-fff"));}catch(Exception e){LauncherLog.Write(sessionRoot,"Session tracking unavailable: "+e.GetType().Name);}Process process;
            string observedBuild=LauncherPlatform.Checkout(sessionRoot)?"":Core.GameBuildHash(sessionRoot);lastWindowObserved=false;var previousState=WindowState;
            info.Environment["TSFP_CAPTURE_SESSION"]=id??"";
            try{process=Process.Start(info);}catch{if(id!=null)GameSessions.CancelLaunch(sessionRoot,id);throw;}
            try{if(id!=null)GameSessions.Started(sessionRoot,id,process);}catch(Exception e){LauncherLog.Write(sessionRoot,"Session start observation: "+e.Message);}
            gameRunning=true;Refresh();
#if LINUX
            if(!LinuxHandheld.Profile.GamingMode)WindowState=WindowState.Minimized;
#else
            WindowState=WindowState.Minimized;
#endif
            try{Directory.CreateDirectory(Core.PathIn(sessionRoot,"logs"));var stdout=NativeHost.Drain(process.StandardOutput.BaseStream,Core.PathIn(sessionRoot,"logs/native-play.out"));var stderr=NativeHost.Drain(process.StandardError.BaseStream,Core.PathIn(sessionRoot,"logs/native-play.err"));
                while(!process.HasExited){if(!lastWindowObserved)lastWindowObserved=NativeHost.GameWindowReady(process.Id);await Task.Delay(500);string report=CrashReports.Latest(sessionRoot);if(report!=null && report!=previous && CrashReports.IsHang(sessionRoot,report)){previous=report;CrashReports.Trim(sessionRoot,report);
#if LINUX
                    WindowState=LinuxHandheld.Profile.GamingMode?WindowState.FullScreen:WindowState.Normal;
#else
                    WindowState=WindowState.Normal;
#endif
                    Maintenance(true);Status("The game may be stalled. A local hang report is available; the game is still running.");}}
                await process.WaitForExitAsync();await Task.WhenAll(stdout,stderr);try{if(id!=null)GameSessions.Complete(sessionRoot,id,process);}catch(Exception e){LauncherLog.Write(sessionRoot,"Session completion deferred: "+e.GetType().Name);}int exit=process.ExitCode;
                if(!LauncherPlatform.Checkout(sessionRoot))await Task.Run(()=>Core.FinishGameSession(sessionRoot,observedBuild,lastWindowObserved,exit));string latestReport=CrashReports.Latest(sessionRoot);if(latestReport!=null)CrashReports.Trim(sessionRoot,latestReport);
                Status(exit==0?"Game closed.":"Game closed unexpectedly. Open Diagnostics to review its local report.");if(exit!=0||latestReport!=previous)Maintenance(true);return exit;
            }finally{gameRunning=false;process.Dispose();WindowState=previousState;Activate();Refresh();}
        }

        async Task Import(bool folder)
        {
            string source;
#if LINUX
            if(deckControls!=null)source=await deckControls.PickGameData(folder);
            else
#endif
            if(folder){var picked=await StorageProvider.OpenFolderPickerAsync(new FolderPickerOpenOptions{Title="Choose extracted US Xbox game files",AllowMultiple=false});source=picked.FirstOrDefault()?.TryGetLocalPath();}
            else{var picked=await StorageProvider.OpenFilePickerAsync(new FilePickerOpenOptions{Title="Choose your US Xbox ISO",AllowMultiple=false,FileTypeFilter=new[]{new FilePickerFileType("Xbox ISO"){Patterns=new[]{"*.iso"}}}});source=picked.FirstOrDefault()?.TryGetLocalPath();}
            if(source==null||busy||gameRunning)return;busy=true;Refresh();Status("Importing game data…");
            try{var destination=Core.PathIn(root,LauncherPlatform.Data(root));await Task.Run(()=>{if(folder)TsfpImport.ImportFolder(source,destination);else TsfpImport.ImportIso(source,destination);});Status("Game data imported.");}
            finally{busy=false;Refresh();}
        }
        async Task Install(Release release)
        {
            if(release==null||busy)return;Core.Require(!LauncherPlatform.Checkout(root),"Release updates cannot overwrite a developer checkout.");Core.Require(!gameRunning&&!Core.GameRunning(),"Close the game before updating.");
            if(!await Confirm("Install "+release.Tag+"?","This replaces the game runtime and restarts the launcher. Saves, game data and settings are preserved. Back up saves before testing; save and network compatibility can vary."))return;
            if(busy||gameRunning)return;busy=true;operation=new CancellationTokenSource();Refresh();Find<Control>("PauseDownloadButton").IsVisible=true;Find<Control>("UpdateProgress").IsVisible=true;
            try{string pending=Core.PathIn(root,".launcher/pending");Core.Require(!Directory.Exists(pending),"An unfinished update is staged. Restart for recovery before continuing.");Directory.CreateDirectory(pending);
                try{string zip=Path.Combine(pending,"release.zip");await client.Download(release,zip,new TransferProgress(snapshot=>{Label("TransferDetails",snapshot.Summary);Find<Control>("TransferDetails").IsVisible=true;Find<ProgressBar>("UpdateProgress").Value=snapshot.Percent;}),operation.Token,Core.PathIn(root,".launcher/downloads/game"));
                    Find<ProgressBar>("UpdateProgress").IsIndeterminate=true;Find<Button>("PauseDownloadButton").Content="Cancel preparation";
                    var preparation=new Progress<string>(message=>{Status(message);Label("TransferDetails",message);});
                    using(var progress=new UpdateProgress(root,preparation))
                        await Task.Run(()=>Core.Unpack(zip,Path.Combine(pending,"payload"),release.Tag,operation.Token,progress));
                    operation.Token.ThrowIfCancellationRequested();
                    Find<Control>("PauseDownloadButton").IsVisible=false;
                    GameChannels.Save(root,release.Channel);Core.Write(Path.Combine(pending,"release.json"),Json.Encode(new{version=release.Tag}));File.Delete(zip);Status("Opening the installation progress window…");Label("TransferDetails","Preparing the installer; keep the launcher open.");await NativeStartup.HandoffGame(root);}
                catch{if(!NativeStartup.HandingOff)Core.DiscardGameStaging(root);throw;}
            }finally{operation.Dispose();operation=null;if(!NativeStartup.HandingOff){Find<ProgressBar>("UpdateProgress").IsIndeterminate=false;Find<Button>("PauseDownloadButton").Content="Pause download";busy=false;Find<Control>("PauseDownloadButton").IsVisible=false;Find<Control>("TransferDetails").IsVisible=false;Find<Control>("UpdateProgress").IsVisible=false;Refresh();}}
        }
        async Task Rollback(){if(busy||gameRunning)return;if(await Confirm("Restore previous game?","The launcher restarts after restoring the previous game. Your saves and settings stay unchanged.")){if(busy||gameRunning)return;busy=true;Refresh();try{await NativeStartup.HandoffGame(root,true);}finally{if(!NativeStartup.HandingOff){busy=false;Refresh();}}}}
        void ShowSaves(){if(busy||gameRunning||(!render&&Core.GameRunning())){Status("Close the game before managing saves.");return;}if(savesPage==null){savesPage=new SavesPage(root,render,installationLock!=null);savesPage.OpenFolder+=OpenFolder;savesPage.OpenSaveLocation+=path=>{Directory.CreateDirectory(path);NativeHost.Open(path);};savesPage.PickSaveFolder=async()=>{
#if LINUX
                if(deckControls!=null)return await deckControls.PickFolder("Choose your save folder");
#endif
                var picked=await StorageProvider.OpenFolderPickerAsync(new FolderPickerOpenOptions {Title="Choose TimeSplitters save folder",AllowMultiple=false});return picked.FirstOrDefault()?.TryGetLocalPath();};savesPage.PickMapExportFile=async name=>{var picked=await StorageProvider.SaveFilePickerAsync(new FilePickerSaveOptions {Title="Export MapMaker map",SuggestedFileName=name,DefaultExtension="tsmap",ShowOverwritePrompt=true,FileTypeChoices=new[]{new FilePickerFileType("TimeSplitters map"){Patterns=new[]{"*.tsmap"}}}});return picked?.TryGetLocalPath();};savesPage.PickMapImportFile=async()=>{var picked=await StorageProvider.OpenFilePickerAsync(new FilePickerOpenOptions {Title="Import MapMaker map",AllowMultiple=false,FileTypeFilter=new[]{new FilePickerFileType("TimeSplitters map"){Patterns=new[]{"*.tsmap"}}}});return picked.FirstOrDefault()?.TryGetLocalPath();};savesPage.PickMusicFiles=async()=>{var picked=await StorageProvider.OpenFilePickerAsync(new FilePickerOpenOptions {Title="Import music",AllowMultiple=true,FileTypeFilter=new[]{new FilePickerFileType("Music (WAV, MP3)"){Patterns=MusicLibrary.PickerPatterns.Split(';')}}});var paths=picked.Select(p=>p.TryGetLocalPath()).Where(p=>p!=null).ToArray();return paths.Length==0?null:paths;};savesPage.RecycleMusic=MoveToTrash;savesPage.BusyChanged+=value=>{busy=value;Refresh();};Find<ContentControl>("SavesHost").Content=savesPage.View;}savesPage.Reload();Page("SavesHost");}
        void ShowSettings(){if(gameRunning||busy){Status("Close the game and finish operations before changing settings.");return;}if(settings==null){settings=new SettingsPage(new ResourceDictionary(),root,render,textureUpdatesState);settings.TextureBusyChanged+=value=>{busy=value;Refresh();};settings.Saved+=()=>{Status("Settings saved.");Refresh();};settings.Cancelled+=()=>{Page("CommandCenter");Find<ContentControl>("SettingsHost").Content=null;settings=null;Status("Unsaved settings discarded.");};Find<ContentControl>("SettingsHost").Content=settings.View;}Page("SettingsHost");}
        async Task News()
        {
            if(newsPage==null){newsPage=new NativeNews(root,client,()=>SelectedGameChannel);Find<ContentControl>("NewsHost").Content=newsPage.View;}
            Page("NewsHost");await newsPage.Refresh();
        }
        NativeVersions versionsPage;
        async Task Versions()
        {
            if(versionsPage==null){versionsPage=new NativeVersions(root,client,()=>busy||gameRunning,Install);Find<ContentControl>("VersionsHost").Content=versionsPage.View;}
            Page("VersionsHost");await versionsPage.Load(true);
        }
        NativeMaintenance maintenance;
        void Maintenance(bool diagnostics=false)
        {
            if(maintenance==null){consolePage=new ConsolePage(root,render,true);maintenance=new NativeMaintenance(root,this,consolePage);Find<ContentControl>("MaintenanceHost").Content=maintenance.View;}
            maintenance.Select(diagnostics);Page("MaintenanceHost");
        }
        internal async Task Maintain(Func<CancellationToken,Task> action)
        {
            Core.Require(!busy,"Finish the current operation first.");busy=true;operation=new CancellationTokenSource();Refresh();
            try{await action(operation.Token);}finally{operation.Dispose();operation=null;if(!NativeStartup.HandingOff){busy=false;Refresh();}}
        }
        internal void CancelMaintenance(){operation?.Cancel();}
        internal async Task Repair(bool launcher,CancellationToken token)
        {
            Core.Require(!gameRunning&&!Core.GameRunning(),"Close the game before repairing files.");
            Core.Require(!LauncherPlatform.Checkout(root),"Rebuild development files from source. Release repair is available in portable installations.");
            if(launcher){var release=await client.FindLauncher(LauncherVersion.Value,token);Core.Require(await SelfUpdate.Prepare(root,release,client,null,token,true),"Launcher repair could not be staged.");NativeStartup.Handoff(root);}
            else {await InstallationMaintenance.PrepareGameRepair(root,Core.InstalledVersion(root),client,null,token);token.ThrowIfCancellationRequested();await NativeStartup.HandoffGame(root);}
        }
        public static TextBlock Text(string text,int size=13)=>new TextBlock{Text=text,FontSize=size,Foreground=Brush.Parse("#E4EDF5"),TextWrapping=TextWrapping.Wrap,Margin=new Thickness(0,0,0,10)};
        public static Button Button(string label,Action action){var b=new Button{Content=label,Margin=new Thickness(0,4,0,8),Padding=new Thickness(16,10),HorizontalAlignment=HorizontalAlignment.Left};b.Click+=(s,e)=>action();return b;}
        public static StackPanel Heading(string eyebrow,string title,string description){var p=new StackPanel{Margin=new Thickness(30,24,30,18),Spacing=8};p.Children.Add(Text(eyebrow,11));p.Children.Add(Text(title,28));p.Children.Add(Text(description,13));return p;}
        public static ScrollViewer Scroll(Control content)=>new ScrollViewer{Content=content,HorizontalScrollBarVisibility=Avalonia.Controls.Primitives.ScrollBarVisibility.Disabled};
        Window MessageDialog(string title,string text,bool confirmation)
        {
            var dialog=new Window{Title=title,Width=Math.Min(480,Math.Max(280,ClientSize.Width-24)),SizeToContent=SizeToContent.Height,CanResize=false,
                WindowStartupLocation=WindowStartupLocation.CenterOwner,Background=PageTheme.Brush("#102031"),FontFamily=Ui.Serif};
            // Owned windows have a separate style scope. Load the same translated
            // button templates used by the shared pages instead of Fluent defaults.
            Ui.Theme(dialog);
            var panel=new StackPanel{Margin=new Thickness(24),Spacing=24};
            var message=PageTheme.Text(text,14);message.MaxWidth=dialog.Width-72;
            panel.Children.Add(new ScrollViewer{Content=message,MaxHeight=Math.Min(360,Math.Max(80,ClientSize.Height-160)),
                HorizontalScrollBarVisibility=Avalonia.Controls.Primitives.ScrollBarVisibility.Disabled});
            var actions=new StackPanel{Orientation=Orientation.Horizontal,HorizontalAlignment=HorizontalAlignment.Right,Spacing=12};
            if(confirmation){
                var cancel=new Button{Content="Cancel",MinWidth=100,IsCancel=true};
                cancel.Click+=(s,e)=>dialog.Close(false);PageTheme.Secondary(cancel);actions.Children.Add(cancel);
            }
            var accept=new Button{Content=confirmation?"Continue":"Close",MinWidth=100};
            accept.Click+=(s,e)=>dialog.Close(true);PageTheme.Primary(accept);actions.Children.Add(accept);
            panel.Children.Add(actions);dialog.Content=new Border{Background=dialog.Background,Child=panel};
#if LINUX
            if(LinuxHandheld.Profile.Enabled){dialog.Opened+=(s,e)=>LinuxHandheld.Style((Control)dialog.Content);new DeckControls(dialog,root,()=>dialog.Content as Control,()=>true,()=>dialog.Close(false));}
#endif
            return dialog;
        }
        public Task<bool> Confirm(string title,string text)=>MessageDialog(title,text,true).ShowDialog<bool>(this);
        async Task Render()
        {
            string mode=args.First(a=>a.StartsWith("--render-"));int at=Array.IndexOf(args,mode);string output=args[at+1];
            if(mode=="--render-appearance-check"){await appearance.Validate(output);Close();return;}
            if(mode.Contains("confirm")||mode.Contains("alert")){
                string message="This replaces the game runtime and restarts the launcher. Saves, game data and settings are preserved. Back up saves before testing; save and network compatibility can vary.";
                if(mode.Contains("long"))message+="\n\n"+string.Join("\n\n",Enumerable.Repeat("Matching files will be updated. Other files are kept. You can cancel before installation begins.",8));
                var dialog=MessageDialog(mode.Contains("alert")?"TimeSplitters":"Install v0.3.1-alpha.1?",message,!mode.Contains("alert"));
                var shown=dialog.ShowDialog<bool>(this);await Task.Delay(350);
                var body=(Control)dialog.Content;
                using(var bitmap=new RenderTargetBitmap(PixelSize.FromSize(body.Bounds.Size,1),new Vector(96,96))){bitmap.Render(body);bitmap.Save(output);}
                dialog.Close(false);await shown;Close();return;
            }
            if(mode.Contains("settings")){ShowSettings();if(mode.Contains("graphics"))settings.SelectTab(1);if(mode.Contains("discord"))settings.SelectTab(2);if(mode.Contains("audio"))settings.SelectTab(3);}
            if(mode.Contains("repair")||mode.Contains("diagnostics"))Maintenance(mode.Contains("diagnostics"));
            if(mode.Contains("versions")){versionsPage=new NativeVersions(root,client,()=>false,Install);Find<ContentControl>("VersionsHost").Content=versionsPage.View;Page("VersionsHost");}
            if(mode.Contains("news")){newsPage=new NativeNews(root,client,()=>SelectedGameChannel);Find<ContentControl>("NewsHost").Content=newsPage.View;Page("NewsHost");}
            if(mode.Contains("console"))ShowConsole();
            if(mode.Contains("tutorial")){int step=0;for(int i=1;i<=LauncherTutorialPage.StepCount;i++)if(mode.Contains("step"+i))step=i;appearance.PreviewTutorial(step);}
            if(mode.Contains("game-data"))Find<Expander>("GameDataExpander").IsExpanded=true;
            if(mode.Contains("download")){
                var snapshot=new TransferSnapshot{Phase="Downloading",Bytes=(long)(22.2*1048576),Total=(long)(84.5*1048576),BytesPerSecond=1.7*1048576};
                Label("ReleaseTitle","Available: v0.3.1-alpha.1");Label("ReleaseDescription","Available to install. Open Home to install the game runtime.");Label("UpdateStateLabel","CHECKED");
                Label("TransferDetails",snapshot.Summary);Find<Control>("TransferDetails").IsVisible=true;
                Find<ProgressBar>("UpdateProgress").Value=snapshot.Percent;Find<Control>("UpdateProgress").IsVisible=true;
                Find<Control>("PauseDownloadButton").IsVisible=true;Find<Control>("UpdateButton").IsVisible=false;Find<Control>("CheckButton").IsVisible=false;
            }
            int width=mode.Contains("deck")?(int)Width:mode.Contains("compact")?1000:1152,
                height=mode.Contains("deck")?(int)Height:mode.Contains("compact")?720:772;
            Width=width;Height=height;
            await Task.Delay(350);var visual=(Control)Content;visual.Measure(new Size(width,height));visual.Arrange(new Rect(0,0,width,height));
            if(mode.Contains("scrolled")){var scroll=Find<ScrollViewer>("HomeCardsScroll");scroll.Offset=new Vector(0,scroll.Extent.Height);await Task.Delay(100);}
            using(var bitmap=new RenderTargetBitmap(new PixelSize(width,height),new Vector(96,96))){bitmap.Render(visual);bitmap.Save(output);}Close();
        }
    }
}
