using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using TimeSplitters.Launcher;
#if MACOS || LINUX
using Avalonia;
using Avalonia.Controls;
using Avalonia.Interactivity;
using Avalonia.LogicalTree;
using Element = Avalonia.Controls.Control;
#else
using System.Windows;
using System.Windows.Controls;
using Element = System.Windows.FrameworkElement;
#endif

// Exactly the same behavioral contracts run against the real WPF and Avalonia pages.
public static class LauncherSharedUiChecks
{
    static int passed;
    static void SetupRuntime(string folder)
    {
        Core.Write(Core.PathIn(folder,LauncherPlatform.GamePath(folder)),"inert setup-presence fixture");
        Core.Write(Core.PathIn(folder,LauncherPlatform.LaunchScript),"inert setup-launch fixture");
    }
    sealed class OfflineLookup : System.Net.Http.HttpMessageHandler
    {
        public bool Stall;
        public readonly System.Threading.Tasks.TaskCompletionSource<System.Net.Http.HttpResponseMessage> Pending=new System.Threading.Tasks.TaskCompletionSource<System.Net.Http.HttpResponseMessage>();
        protected override System.Threading.Tasks.Task<System.Net.Http.HttpResponseMessage> SendAsync(System.Net.Http.HttpRequestMessage request,System.Threading.CancellationToken token)
        {return Stall?Pending.Task:System.Threading.Tasks.Task.FromResult(new System.Net.Http.HttpResponseMessage(System.Net.HttpStatusCode.ServiceUnavailable));}
    }
    public static void OfflineStartup()
    {
        using(var endpoint=new OfflineLookup())using(var client=new ReleaseClient(endpoint)){
            bool failed=false;try{SelfUpdate.CheckWithTimeout(client,false,TimeSpan.FromSeconds(1),System.Threading.CancellationToken.None).GetAwaiter().GetResult();}catch(Exception){failed=true;}
            Need(failed,"Unavailable lookup was hidden instead of offering a choice");
        }
        using(var endpoint=new OfflineLookup {Stall=true})using(var client=new ReleaseClient(endpoint)){
            bool timedOut=false;try{SelfUpdate.CheckWithTimeout(client,false,TimeSpan.FromMilliseconds(20),System.Threading.CancellationToken.None).GetAwaiter().GetResult();}catch(TimeoutException){timedOut=true;}
            endpoint.Pending.TrySetCanceled();Need(timedOut,"Stalled lookup exceeded the startup deadline");
        }
        using(var endpoint=new OfflineLookup {Stall=true})using(var client=new ReleaseClient(endpoint))using(var stop=new System.Threading.CancellationTokenSource()){
            var pending=SelfUpdate.CheckWithTimeout(client,false,TimeSpan.FromMinutes(1),stop.Token);stop.Cancel();bool cancelled=false;
            try{pending.GetAwaiter().GetResult();}catch(OperationCanceledException){cancelled=true;}
            endpoint.Pending.TrySetCanceled();Need(cancelled,"User cancellation was swallowed");
        }
        bool previous=OfflineSession.Enabled;
        try {OfflineSession.Enabled=true;int requests=0;using(var textures=new TextureUpdateCheck("unused",token=>{requests++;return System.Threading.Tasks.Task.FromResult<TextureRelease>(null);})){
            textures.CheckAsync().GetAwaiter().GetResult();textures.StartIfOptedIn().GetAwaiter().GetResult();Need(requests==0,"Offline session contacted texture-update service");
        }}finally{OfflineSession.Enabled=previous;}
    }
    static void Need(bool value,string message){if(!value)throw new Exception(message);}
    static void Test(string name,Action action){action();passed++;Console.WriteLine("PASS shared UI: "+name);}
    static void Click(Button button){button.RaiseEvent(new RoutedEventArgs(Button.ClickEvent));}
    static IEnumerable<Element> All(Element root)
    {
#if MACOS || LINUX
        return root.GetLogicalDescendants().OfType<Element>();
#else
        return LogicalTreeHelper.GetChildren(root).OfType<Element>().SelectMany(c=>new[]{c}.Concat(All(c)));
#endif
    }
    static bool Shown(Element view)
    {
#if MACOS || LINUX
        return view.IsVisible;
#else
        return view.Visibility==Visibility.Visible;
#endif
    }
    static T Find<T>(Element root,string name) where T:Element { return All(root).OfType<T>().Single(c=>c.Name==name); }
    public static void ConsolePresentation()
    {
        foreach(string pipe in new[]{"[OUT] ","[ERR] "}){
            Need(GameLogTail.Severity(pipe+"[WARN] Optional lookup failed")==ConsoleSeverity.Warning,"Warning must not become an error because of its pipe or wording");
            Need(GameLogTail.Severity(pipe+"[INFO] Error reporting enabled")==ConsoleSeverity.Info,"Explicit information level lost");
            Need(GameLogTail.Severity(pipe+"[TRACE] frame=24")==ConsoleSeverity.Debug,"Trace importance lost");
            Need(GameLogTail.Severity(pipe+"[PRESENT] failed=0")==ConsoleSeverity.Normal,"Healthy counters must stay neutral");
            Need(GameLogTail.Severity(pipe+"[PRESENT] failed=1")==ConsoleSeverity.Error,"Positive failure counter lost");
            Need(GameLogTail.Severity(pipe+"[FATAL] Device lost")==ConsoleSeverity.Error,"Fatal message not prominent");
        }
        string sample="[OUT] [INFO] Ready café\n[ERR] Warning: reconnecting\n[OUT] [ERROR] Device lost\n[OUT] [DEBUG] retries=1";
        var output=new ConsoleOutput();output.Text=sample;
        Need(output.IsReadOnly&&output.Text==sample,"Console must retain read-only original text");
#if MACOS || LINUX
        var text=(SelectableTextBlock)((ScrollViewer)output.Content).Content;
        var runs=text.Inlines.OfType<Avalonia.Controls.Documents.Run>().ToArray();
        Need(string.Concat(runs.Select(r=>r.Text))==sample,"Native copy source lost text or line breaks");
        Need(runs.Select(r=>r.Foreground.ToString()).Distinct().Count()==4,"Native severity runs lost distinct colors");
#else
        var rich=(RichTextBox)output.Content;var paragraph=(System.Windows.Documents.Paragraph)rich.Document.Blocks.FirstBlock;
        var runs=paragraph.Inlines.OfType<System.Windows.Documents.Run>().ToArray();
        Need(rich.IsReadOnly&&string.Concat(runs.Select(r=>r.Text))==sample,"WPF copy source lost text or line breaks");
        Need(runs.Select(r=>r.Foreground.ToString()).Distinct().Count()==4,"WPF severity runs lost distinct colors");
#endif
        output.Text="";Need(output.Text=="","Console clear failed");
    }
    public static void HomeStatusLayout()
    {
        var kind=new TextBlock {Text="UP TO DATE",FontSize=8};var status=new TextBlock {Text="Game closed.",FontSize=10};
        var texture=new TextBlock {Text="Texture check unavailable - a longer explanation must fit without covering the other status",FontSize=10};
        var progress=new ProgressBar();var home=new HomeStatusPage(kind,status,texture,progress);
        foreach(double width in new[]{300d,536d,780d}){
            home.View.Measure(new Size(width,100));home.View.Arrange(new Rect(0,0,width,100));
#if MACOS || LINUX
            double kindBottom=kind.TranslatePoint(new Point(0,kind.Bounds.Height),home.View).Value.Y;
            double textureTop=texture.TranslatePoint(new Point(0,0),home.View).Value.Y;
            double textureBottom=texture.TranslatePoint(new Point(0,texture.Bounds.Height),home.View).Value.Y;
            double progressTop=progress.TranslatePoint(new Point(0,0),home.View).Value.Y;
#else
            double kindBottom=kind.TranslatePoint(new Point(0,kind.ActualHeight),home.View).Y;
            double textureTop=texture.TranslatePoint(new Point(0,0),home.View).Y;
            double textureBottom=texture.TranslatePoint(new Point(0,texture.ActualHeight),home.View).Y;
            double progressTop=progress.TranslatePoint(new Point(0,0),home.View).Y;
#endif
            Need(kindBottom<=textureTop&&textureBottom<=progressTop,"Home status lines or progress overlap at width "+width);
            Need(texture.DesiredSize.Height>=10,"Texture status text was clipped vertically");
        }
    }
    public static int Run()
    {
#if MACOS || LINUX
        return RunCore();
#else
        Exception failure=null;var thread=new System.Threading.Thread(()=>{try{RunCore();}catch(Exception e){failure=e;}});
        thread.SetApartmentState(System.Threading.ApartmentState.STA);thread.IsBackground=true;thread.Start();
        Need(thread.Join(60000),"Shared UI tests timed out");if(failure!=null)throw failure;return 0;
#endif
    }
    static string Tip(Button button)
    {
#if MACOS || LINUX
        return Convert.ToString(ToolTip.GetTip(button));
#else
        return Convert.ToString(button.ToolTip);
#endif
    }
    static string TestBase()
    {
#if MACOS || LINUX
        // macOS's /var temp alias is a symlink; production intentionally rejects it.
        return Path.GetFullPath(".");
#else
        return Path.GetTempPath();
#endif
    }
    static Dictionary<string,object> ChannelRecord(string tag,bool preview=false)
    {
        string asset="TimeSplitters-Future-Perfect-PC-"+tag+"-"+LauncherPlatform.AssetSuffix+".zip";
        return Json.Object(Json.Encode(new {tag_name=tag,prerelease=preview,draft=false,body="Notes",assets=new[]{new {
            name=asset,state="uploaded",size=100,digest="sha256:"+new string('a',64),browser_download_url=ReleaseClient.ReleasesPage+"/download/"+tag+"/"+asset}}}));
    }
    static int RunCore()
    {
        string root=Path.Combine(TestBase(),"tsfp-shared-ui-"+Guid.NewGuid().ToString("N"));Directory.CreateDirectory(root);
        try {
            Test("main Update now only offers a strictly newer release on the current branch",()=>{
                foreach(var item in new[]{new[]{"v1.0.0","v1.1.0","stable"},new[]{"v1.1.0-beta.1","v1.1.0-beta.2","beta"},new[]{"v1.1.0-inputs.1","v1.1.0-inputs.2","inputs"}}){
                    var release=new Release {Tag=item[1],Channel=item[2]};Need(GameUpdateActionPage.NewerOnCurrentBranch(release,item[0],item[2]),"Same-branch newer version was hidden");
                    Need(!GameUpdateActionPage.NewerOnCurrentBranch(release,item[1],item[2]),"Current version offered an update");
                    Need(!GameUpdateActionPage.NewerOnCurrentBranch(new Release {Tag=item[0],Channel=item[2]},item[1],item[2]),"Older version offered an update");
                    Need(!GameUpdateActionPage.NewerOnCurrentBranch(release,item[0],item[2]=="stable"?"beta":"stable"),"Other selected branch replaced Play");
                }
                Need(!GameUpdateActionPage.NewerOnCurrentBranch(new Release {Tag="v9.0.0-beta.1",Channel="beta"},"v1.0.0","stable"),"Other release branch replaced Play");
                Need(!GameUpdateActionPage.NewerOnCurrentBranch(null,"v1.0.0","stable")&&!GameUpdateActionPage.NewerOnCurrentBranch(new Release {Tag="v1.1.0",Channel="stable"},"","stable")&&!GameUpdateActionPage.NewerOnCurrentBranch(new Release {Tag="invalid",Channel="stable"},"v1.0.0","stable"),"Missing or malformed release offered an update");
            });
            Test("offline startup reports bounded lookup failures and session mode suppresses checks",OfflineStartup);
            Test("Play current version only dispatches while offered and playable",()=>{
                var choice=new GameUpdateActionPage();int plays=0;choice.PlayCurrentRequested+=()=>plays++;
                Click(choice.PlayCurrent);Need(plays==0,"Hidden opt-out launched the game");choice.Update(true,true,"v1.0.0");Click(choice.PlayCurrent);Need(plays==1&&Tip(choice.PlayCurrent).Contains("v1.0.0"),"Opt-out did not dispatch the installed version command");
                choice.Update(true,false,"v1.0.0");Click(choice.PlayCurrent);choice.Update(false,true,"v1.0.0");Click(choice.PlayCurrent);Need(plays==1&&!choice.PlayCurrent.IsEnabled,"Disabled or withdrawn opt-out launched the game");
            });
#if MACOS || LINUX
            Test("native main action prioritizes update, retains Play and locks both during gameplay",()=>{
                string folder=Path.Combine(root,"update-main");Directory.CreateDirectory(folder);File.WriteAllText(Core.PathIn(folder,"BUILD.json"),Json.Encode(new {version="v1.0.0"}));
                var window=new NativeWindow(folder,new[]{"--render-primary-test","unused.png"});
                var flags=System.Reflection.BindingFlags.Instance|System.Reflection.BindingFlags.NonPublic;
                Action<string,object> set=(name,value)=>typeof(NativeWindow).GetField(name,flags).SetValue(window,value);
                var appearance=typeof(NativeWindow).GetField("appearance",flags).GetValue(window);Action refresh=()=>appearance.GetType().GetMethod("Refresh",flags).Invoke(appearance,null);
                try{
                    var primary=Find<Button>((Element)window.Content,"MainGameAction");var play=Find<Button>((Element)window.Content,"PlayCurrentVersion");var update=window.FindControl<Button>("UpdateButton");
                    var candidate=new Release {Tag="v1.1.0",Channel="stable"};typeof(NativeWindow).GetMethod("SetChannels",flags).Invoke(window,new object[]{new[]{candidate},"stable"});
                    set("latest",candidate);update.IsEnabled=true;refresh();Need(Convert.ToString(primary.Content)=="UPDATE NOW"&&primary.IsEnabled&&play.IsVisible&&play.IsEnabled,"Native update did not retain opt-out Play");
                    set("gameRunning",true);typeof(NativeWindow).GetMethod("Refresh",flags).Invoke(window,null);Need(!primary.IsEnabled&&Convert.ToString(primary.Content).Contains("PLAYING")&&!play.IsVisible,"Running game exposed update or opt-out");set("gameRunning",false);typeof(NativeWindow).GetMethod("Refresh",flags).Invoke(window,null);Need(Convert.ToString(primary.Content)=="UPDATE NOW"&&play.IsVisible,"Update offer did not return after the game closed");
                    set("appearanceOffline",true);refresh();Need(Convert.ToString(primary.Content)=="PLAY OFFLINE"&&primary.IsEnabled&&!play.IsVisible,"Offline state retained a stale update or lost Play offline");set("appearanceOffline",false);
                    set("latest",new Release {Tag="v1.0.0",Channel="stable"});refresh();Need(Convert.ToString(primary.Content)=="PLAY"&&!play.IsVisible,"Up-to-date native install did not return to Play");
                }finally{window.Close();}
            });
#endif
            Test("automatic release checks share focus deadlines, defer busy work and never overlap",()=>{
                var now=TimeSpan.Zero;var checks=new ReleaseCheckSchedule(()=>now);
                Need(!checks.TryBegin(true,true),"Background request ran before startup checking");
                Need(checks.TryBegin(false,true),"Startup/manual check was blocked");
                now=TimeSpan.FromMinutes(8);
                Need(!checks.TryBegin(true,true)&&!checks.TryBegin(false,true),"Overlapping release request started");
                checks.Complete();now+=TimeSpan.FromMinutes(4);
                Need(!checks.TryBegin(true,true),"Focus bypassed the polling interval");
                now+=TimeSpan.FromMinutes(1);
                Need(!checks.TryBegin(true,false),"Download/game activity did not defer checking");
                Need(checks.TryBegin(true,true),"Deferred check did not resume when idle");
                checks.Complete();
                Need(checks.TryBegin(false,true),"Manual refresh could not bypass the deadline");
                checks.Complete();now+=ReleaseCheckSchedule.Interval;
                Need(checks.TryBegin(true,true),"A failed/manual attempt prevented the next periodic check");
                checks.Stop();checks.Complete();now+=ReleaseCheckSchedule.Interval;
                Need(!checks.TryBegin(true,true)&&!checks.TryBegin(false,true),"Closed launcher started another request");
            });
            Test("tutorial spotlight leaves its live target clear and dims the rest",()=>{
                var shade=new TutorialShade();shade.SetSpotlight(new Rect(10,20,100,40));var mask=shade.Mask(new Size(300,200));
                Need(!mask.FillContains(new Point(60,40)),"Highlighted control is still covered by the scrim");Need(mask.FillContains(new Point(200,100)),"Background lost its dimming");
                shade.SetSpotlight(null);Need(shade.Mask(new Size(300,200)).FillContains(new Point(60,40)),"Welcome screen retained a stale spotlight");
            });
            Test("launcher tour covers new and returning users, skips once, replays and preserves personal files",()=>{
                string folder=Path.Combine(root,"tutorial");Directory.CreateDirectory(folder);string personal=Core.PathIn(folder,"Settings/personal.txt");Directory.CreateDirectory(Path.GetDirectoryName(personal));File.WriteAllText(personal,"keep my settings");
                var page=new LauncherTutorialPage(folder,false);Need(page.ShouldOffer,"First-time tour was not offered");int closed=0;page.Closed+=()=>closed++;page.Open();Need(page.IsOpen&&page.Index==0,"Tour did not start at the invitation");
                Click(page.Next);Need(page.Index==1&&page.Target=="play","First step did not identify Play");Click(page.Back);Need(page.Index==0,"Tour Back did not work");Click(page.Skip);Need(!page.IsOpen&&closed==1&&!page.ShouldOffer,"Skip did not close exactly once");
                var replay=new LauncherTutorialPage(folder,true);Need(!replay.ShouldOffer,"Skipped tour was offered again");replay.Open();Need(Find<TextBlock>(replay.View,"TutorialTitle").Text.Contains("Familiar"),"Returning-user introduction was lost");
                for(int index=0;index<LauncherTutorialPage.StepCount;index++)Click(replay.Next);Need(replay.Index==LauncherTutorialPage.StepCount&&replay.IsOpen,"Tour missed a step");Click(replay.Next);Need(!replay.IsOpen&&!new LauncherTutorialPage(folder,false).ShouldOffer,"Completion did not persist");
                Need(File.ReadAllText(personal)=="keep my settings","Tutorial changed personal settings");
                string preview=Path.Combine(root,"tutorial-render");Directory.CreateDirectory(preview);var render=new LauncherTutorialPage(preview,false,false);render.Open();render.Dismiss();Need(!File.Exists(Core.PathIn(preview,".launcher/tutorial.json")),"Render-only tutorial wrote a preference");
            });
            Test("offline setup names the installed version rather than an undownloaded update",()=>{
                string folder=Path.Combine(root,"offline-installed-version");SetupRuntime(folder);
                var page=new LauncherTutorialPage(folder,false,false);var requests=new List<string>();page.SetupRequested+=requests.Add;
                page.UpdateSetup(true,true,true,false,"Update v0.8.0 has not downloaded","v0.7.0");page.Open();Click(page.Next);
                string copy=String.Join("\n",All(page.View).OfType<TextBlock>().Select(t=>t.Text));
                Need(page.Index==3&&copy.Contains("v0.7.0")&&!copy.Contains("v0.8.0"),"Setup advertised the undownloaded version");
                Need(copy.Contains("separate download")&&Convert.ToString(page.Next.Content)=="Play installed","Offline setup confused Play with an update");
                Click(page.Next);Need(requests.SequenceEqual(new[]{"play"})&&!page.IsOpen,"Playing the installed version attempted installation");
            });
            Test("setup rejects absent runtime and rechecks Play, Finish and Explore",()=>{
                foreach(string action in new[]{"play","finish","explore"}) {
                    string folder=Path.Combine(root,"stale-ready-"+action);var page=new LauncherTutorialPage(folder,false);
                    var requests=new List<string>();page.SetupRequested+=requests.Add;
                    page.UpdateSetup(true,true,true,false,"Offline with stale host readiness");page.Open();Click(page.Next);
                    Need(page.Index==1&&requests.Count==0,"Missing runtime displayed the ready completion card");
                    SetupRuntime(folder);page.UpdateSetup(true,true,true,false,"Ready");
                    Need(page.Index==3,"Present runtime did not complete setup");
                    File.Delete(Core.PathIn(folder,LauncherPlatform.GamePath(folder)));
                    Click(action=="play"?page.Next:action=="finish"?page.Skip:page.Explore);
                    Need(page.IsSetup&&page.IsOpen&&page.Index==1&&requests.Count==0,"Stale "+action+" completed setup without runtime");
                    Need(Object.Equals(Json.Object(File.ReadAllText(Core.PathIn(folder,".launcher/tutorial.json")))["setupPending"],true),"Failed completion marked setup finished");
                }
            });
            Test("offline data import cannot complete setup before the runtime is installed",()=>{
                var page=new LauncherTutorialPage(Path.Combine(root,"offline-data-only"),false,false);
                var requests=new List<string>();page.SetupRequested+=requests.Add;
                page.UpdateSetup(false,false,true,false,"Offline: runtime download unavailable");
                page.Open();Click(page.Next);
                Need(page.IsSetup&&page.Index==1,"Imported data skipped runtime installation");
                Need(Convert.ToString(page.Next.Content)=="Check again","Offline setup offered Play");
                Need(!Find<TextBlock>(page.View,"TutorialTitle").Text.Contains("ready to play"),"Data-only installation claimed readiness");
                Click(page.Next);Need(page.IsOpen&&page.Index==1&&requests.SequenceEqual(new[]{"install"}),"Offline check completed setup");
                page.UpdateSetup(false,false,true,true,"Release available");
                Need(page.Index==1&&Convert.ToString(page.Next.Content)=="Install game","Network recovery skipped the actual download");
                Click(page.Next);Need(page.Index==1&&requests.Count==2,"Requesting download implied installation success");
                page.UpdateSetup(false,true,true,false,"Imported data, runtime still absent");
                Need(page.Index==1,"Data readiness alone implied an installed runtime");
                SetupRuntime(Path.Combine(root,"offline-data-only"));page.UpdateSetup(true,true,true,false,"Runtime installed and data validated");
                Need(page.Index==3&&requests.Count==2,"Completed installation did not reach explicit Play");
            });
            Test("guided setup follows installed state, resumes handoff and only requests explicit actions",()=>{
                string folder=Path.Combine(root,"guided-setup");Directory.CreateDirectory(folder);var page=new LauncherTutorialPage(folder,false);var requests=new List<string>();page.SetupRequested+=requests.Add;
                page.UpdateSetup(false,false,false,true,"Release available");page.Open();Need(page.IsSetup&&page.Index==0,"New player did not get setup invitation");
                Click(page.Next);Need(page.Index==1&&requests.Count==0,"Beginning setup started a download automatically");Click(page.Next);Need(requests.SequenceEqual(new[]{"install"}),"Install did not use its explicit action");
                SetupRuntime(folder);var resumed=new LauncherTutorialPage(folder,false);resumed.UpdateSetup(true,false,false,false,"Install finished");resumed.Open();Need(resumed.IsSetup&&resumed.Index==2,"Installer handoff lost setup or repeated welcome");
                resumed.SetupRequested+=requests.Add;Click(resumed.Next);Click(resumed.Back);Need(requests.Skip(1).SequenceEqual(new[]{"iso","folder"}),"Data sources did not route separately");Need(resumed.Index==2,"Cancelled picker advanced setup");
                resumed.UpdateSetup(true,false,false,false,"Wrong game version");Need(resumed.Index==2,"Import failure claimed success");
                resumed.UpdateSetup(true,false,true,false,"Existing data needs attention");Need(Convert.ToString(resumed.Next.Content)=="Review data"&&!resumed.Back.IsEnabled,"Existing data was offered destructive reimport");
                resumed.UpdateSetup(true,true,true,false,"Ready");Need(resumed.Index==3&&requests.Count==3,"Readiness launched game without asking");
                var afterRestart=new LauncherTutorialPage(folder,true);afterRestart.UpdateSetup(true,true,true,false,"Ready");afterRestart.Open();Need(afterRestart.IsSetup&&afterRestart.Index==3,"Ready setup marker was ignored after restart");
                afterRestart.SetupRequested+=requests.Add;Click(afterRestart.Next);Need(!afterRestart.IsOpen&&requests.Last()=="play","Explicit Play did not complete setup");Need(!new LauncherTutorialPage(folder,true).ShouldOffer,"Finished setup was offered again");
                var replaySetup=new LauncherTutorialPage(folder,false);replaySetup.Open();Click(replaySetup.Next);var resumedReplay=new LauncherTutorialPage(folder,false);Need(resumedReplay.ShouldOffer,"Restart lost setup started after a previous dismissal");
                var preview=new LauncherTutorialPage(Path.Combine(root,"guided-preview"),false,false);int previewActions=0;preview.SetupRequested+=action=>previewActions++;preview.UpdateSetup(true,false,false,false,"");preview.PreviewStep(2);Need(preview.Index==2&&previewActions==0&&!File.Exists(Core.PathIn(root,"guided-preview/.launcher/tutorial.json")),"Setup render invoked an action or persisted state");
                string futureFolder=Path.Combine(root,"guided-future");Directory.CreateDirectory(futureFolder);string futurePath=Core.PathIn(futureFolder,".launcher/tutorial.json");string future=Json.Encode(new{schema=2,revision=900,custom="keep"});Core.Write(futurePath,future);var old=new LauncherTutorialPage(futureFolder,false);old.Open();Click(old.Next);Need(File.ReadAllText(futurePath)==future,"Setup start overwrote a future preference");
            });
            Test("ready setup offers an optional complete launcher tour without starting the game",()=>{
                string folder=Path.Combine(root,"setup-explore");var page=new LauncherTutorialPage(folder,false);int commands=0,closed=0;page.SetupRequested+=action=>commands++;page.Closed+=()=>closed++;
                page.UpdateSetup(false,false,false,true,"");page.Open();Click(page.Explore);Need(page.IsSetup&&page.Index==0,"Explore bypassed incomplete setup");
                Click(page.Next);Click(page.Explore);Need(page.IsSetup&&page.Index==1,"Explore skipped installation");
                SetupRuntime(folder);page.UpdateSetup(true,true,true,false,"Ready");Need(page.Index==3,"Ready step missing");Click(page.Explore);
                Need(page.IsOpen&&!page.IsSetup&&page.Index==1&&commands==0&&closed==0,"Explore closed setup or launched a command");
                Need(Find<TextBlock>(page.View,"TutorialTitle").Text=="Jump back into the game","Explore kept the new-install instructions");
                page.UpdateSetup(true,true,true,false,"Ready");Need(page.Index==1,"Host refresh reset the optional tour");
                for(int step=2;step<=LauncherTutorialPage.StepCount;step++){Click(page.Next);Need(page.Index==step,"Optional tour skipped a launcher area");}
                Click(page.Back);Need(page.Index==5&&Convert.ToString(page.Back.Content)=="Back","Setup Settings action leaked into tour Back");Click(page.Next);Click(page.Next);
                Need(!page.IsOpen&&closed==1&&commands==0&&!new LauncherTutorialPage(folder,true).ShouldOffer,"Optional tour failed to finish without launching");
                var marker=Json.Object(File.ReadAllText(Core.PathIn(folder,".launcher/tutorial.json")));Need(Object.Equals(marker["setupPending"],false),"Finished overview retained pending setup");
            });
            Test("handheld mode distinguishes SteamOS desktop, gaming and explicit overrides",()=>{
                Func<string,string> desktop=name=>name=="SteamDeck"?"1":name=="XDG_CURRENT_DESKTOP"?"KDE":null;
                var deck=HandheldProfile.Resolve(new string[0],desktop,"Jupiter");Need(deck.Enabled&&!deck.GamingMode,"Desktop mode was forced fullscreen");
                var gaming=HandheldProfile.Resolve(new string[0],name=>name=="XDG_CURRENT_DESKTOP"?"gamescope":null,"");Need(gaming.Enabled&&gaming.GamingMode,"Gaming session was not detected");
                Need(!HandheldProfile.Resolve(new string[0],name=>null,"Other PC").Enabled,"Ordinary Linux desktop got Deck layout");
                Need(HandheldProfile.Forward(new[]{"--deck","--root","folder","--desktop-mode"}).SequenceEqual(new[]{"--deck","--desktop-mode"}),"Restart options lost or included unrelated arguments");
                Need(!HandheldProfile.HelperArguments(new[]{"--apply-game","root","123","--unknown"})&&!HandheldProfile.HelperArguments(new[]{"--apply-game","root","123","--deck","--deck"})&&HandheldProfile.HelperArguments(new[]{"--apply-game","root","123","--deck","--gaming-mode"}),"Helper accepted unknown/duplicate options or lost Deck options");
                Need(HandheldProfile.Resolve(new[]{"--deck"},name=>null,"").Enabled,"Handheld preview override missing");
                Need(!HandheldProfile.Resolve(new[]{"--desktop-mode"},name=>"gamescope","Galileo").GamingMode,"Desktop override ignored");
            });
            Test("handheld input gates held buttons, repeats navigation and resets after losing focus",()=>{
                var pad=new HandheldPadState();Need(pad.Read(1,0,0,0,true,0)==PadCommand.None,"Held A activated a new window");pad.Read(0,0,0,0,true,1);
                Need(pad.Read(1,0,0,0,true,2)==PadCommand.Accept&&pad.Read(1,0,0,0,true,3)==PadCommand.None,"A repeated or failed");pad.Read(0,0,0,0,true,4);
                Need(pad.Read(0,0,-20000,0,true,5)==PadCommand.Up&&pad.Read(0,0,-20000,0,true,200)==PadCommand.None&&pad.Read(0,0,-20000,0,true,400)==PadCommand.Up,"Stick repeat was uncontrolled");
                pad.Read(0,0,0,0,false,450);Need(pad.Read(1,0,0,0,true,500)==PadCommand.None,"Returning from game reused held A");pad.Read(0,0,0,0,true,501);Need(pad.Read(2,0,0,0,true,502)==PadCommand.Back,"B did not recover after neutral");
            });
#if LINUX
            Test("Deck controller actions and inline pickers retain real UI commands",()=>{
                string folder=Path.Combine(root,"deck-picker");Directory.CreateDirectory(folder);File.WriteAllText(Path.Combine(folder,"default.xbe"),"test");Directory.CreateDirectory(Path.Combine(folder,"pak"));Directory.CreateDirectory(Path.Combine(folder,"xmv"));
                var body=new StackPanel();int clicks=0;var first=new Button{Content="First",MinHeight=44};var second=new Button{Content="Second",MinHeight=44};second.Click+=(s,e)=>clicks++;body.Children.Add(first);body.Children.Add(second);
                var window=new Window {Width=1280,Height=800,Content=body};var controls=new DeckControls(window,folder,()=>body,()=>true,()=>{});
                try{window.Show();window.UpdateLayout();first.Focus();controls.Handle(PadCommand.Next);controls.Handle(PadCommand.Accept);Need(clicks==1,"A did not invoke the focused real button");
                    var pick=controls.PickGameData(true,folder);window.UpdateLayout();controls.Handle(PadCommand.Back);Need(pick.IsCompleted&&pick.Result==null,"B did not cancel the inline picker");
                    var input=new TextBox {Text="draft"};body.Children.Add(input);window.UpdateLayout();input.Focus();controls.Handle(PadCommand.Keyboard);window.UpdateLayout();var overlay=(Control)window.Content;
                    Click(All(overlay).OfType<Button>().Single(b=>Convert.ToString(b.Content)=="a"));Need(input.Text=="draft","Keyboard changed the draft before Done");Click(All(overlay).OfType<Button>().Single(b=>Convert.ToString(b.Content)=="Done"));Need(input.Text=="drafta","Keyboard failed to apply text");
                    input.Focus();controls.Handle(PadCommand.Keyboard);window.UpdateLayout();controls.Handle(PadCommand.Back);Need(input.Text=="drafta","Keyboard cancellation altered the field");
                    var choose=controls.PickFolder("Save folder",folder);window.UpdateLayout();Click(All((Control)window.Content).OfType<Button>().Single(b=>Convert.ToString(b.Content)=="Use this folder"));Need(choose.IsCompleted&&choose.Result==folder,"Inline save-folder selection failed");
                    var selected=controls.PickGameData(true,folder);window.UpdateLayout();Click(All((Control)window.Content).OfType<Button>().Single(b=>Convert.ToString(b.Content)=="Use this folder"));Need(selected.IsCompleted&&selected.Result==folder,"Extracted-data picker ignored a complete folder");
                }finally{controls.Dispose();window.Close();}
            });
#endif
            Test("same-session replay after setup opens the overview",()=>{
                SetupRuntime(Path.Combine(root,"setup-replay"));var page=new LauncherTutorialPage(Path.Combine(root,"setup-replay"),false,false);page.UpdateSetup(true,true,true,false,"Ready");page.Open();Click(page.Next);Click(page.Skip);page.Open();Need(!page.IsSetup&&page.Index==0,"Replay returned to setup after Finish");Click(page.Next);Need(Find<TextBlock>(page.View,"TutorialTitle").Text=="Jump back into the game","Replay kept install instructions");
            });
            Test("shared version menu keeps comparison, markers and offline guards",()=>{
                var stable=new Release {Tag="v1.0.0",Channel="stable"};var beta=new Release {Tag="v1.1.0-beta.1",Channel="beta"};var menu=new GameVersionMenuPage();Release selected=null;menu.Selected+=value=>selected=value;
                menu.Update(new[]{stable,beta},stable,false,false);menu.ShowPreview();Need(All(menu.View).OfType<TextBlock>().Any(t=>t.Text.Contains("online multiplayer")),"Track explanation missing");menu.Select("beta");Need(All(menu.View).OfType<TextBlock>().Any(t=>t.Text=="CURRENT")&&All(menu.View).OfType<TextBlock>().Any(t=>t.Text=="SELECTED"),"Comparison missing");
                menu.Update(new[]{stable,beta},stable,false,true);Need(!menu.IsOpen,"Offline retained a stale confirmation");menu.Confirm();Need(selected==null,"Stale selection installed offline");menu.ShowMain();Need(All(menu.View).OfType<TextBlock>().Any(t=>t.Text.Contains("Offline")),"Offline state missing");menu.Select("beta");menu.Confirm();Need(selected==null,"Offline changed versions");
                menu.Update(new[]{stable,beta},stable,false,false);menu.ShowMain();Need(All(menu.View).OfType<TextBlock>().Any(t=>t.Text.Contains("INSTALLED")),"Installed marker missing");menu.Select("stable");menu.Confirm();Need(selected==null,"Current version reinstalled");menu.Select("beta");menu.Confirm();Need(selected==beta&&!menu.IsOpen,"Selection did not reach host");
            });
#if MACOS || LINUX
            Test("native update failure offers Try again and explicit offline choice",()=>{
                string folder=Path.Combine(root,"startup-recovery");Directory.CreateDirectory(folder);int attempts=0,launches=0,logs=0;
                var window=new NativeStartup(folder,new string[0],token=>{attempts++;if(attempts==1)throw new IOException("Synthetic download failure");return System.Threading.Tasks.Task.CompletedTask;},()=>launches++,()=>logs++,true);
                window.Start().GetAwaiter().GetResult();var body=(Control)window.Content;var retry=All(body).OfType<Button>().Single(b=>Convert.ToString(b.Content)=="Try again");Need(retry.IsVisible&&launches==0,"Failure silently opened launcher");Need(All(body).OfType<Button>().Count(b=>b.IsVisible)==2,"Update failure did not show exactly two choices");Click(retry);Need(attempts==2&&launches==1,"Retry failed");
                var fallback=new NativeStartup(folder,new string[0],token=>{throw new IOException("Offline");},()=>launches++,null,true);fallback.Start().GetAwaiter().GetResult();Click(All((Control)fallback.Content).OfType<Button>().Single(b=>Convert.ToString(b.Content)=="Play offline"));Need(launches==2&&OfflineSession.Enabled,"Explicit offline choice failed");OfflineSession.Enabled=false;
            });
#endif
            Test("launcher tour preserves newer preferences and reoffers an older layout revision",()=>{
                string folder=Path.Combine(root,"tutorial-version");string path=Core.PathIn(folder,".launcher/tutorial.json");Core.Write(path,Json.Encode(new{schema=1,revision=0,custom="keep"}));
                var older=new LauncherTutorialPage(folder,true);Need(older.ShouldOffer,"Older tour revision hid a new layout");older.Open();older.Dismiss();Need(Json.String(Json.Object(File.ReadAllText(path)),"custom")=="keep","Tutorial discarded unknown preference fields");
                string future=Json.Encode(new{schema=2,revision=900,custom="future"});File.WriteAllText(path,future);var newer=new LauncherTutorialPage(folder,true);Need(!newer.ShouldOffer,"Older launcher offered over a newer preference");newer.Open();newer.Dismiss();Need(File.ReadAllText(path)==future,"Replay overwrote a newer preference");
            });
            Test("renderer selection persists, cancels and overrides inherited backend on every host",()=>{
                string folder=Path.Combine(root,"renderer");Directory.CreateDirectory(folder);
                var initial=GameSettings.Load(folder,null);Need(initial.Renderer=="vulkan","New default changed");initial.Save();
                string controls=Core.PathIn(folder,LauncherPlatform.Settings(folder)[0]);
                string baseline=File.ReadAllText(controls);
                string old=Environment.GetEnvironmentVariable("RECOMP_D3D8_BACKEND");
                Environment.SetEnvironmentVariable("RECOMP_D3D8_BACKEND","d3d11");
                try {
                    foreach(object retired in new object[]{"d3d11","invalid",42,true,null}) {
                        var document=Json.Object(baseline);
                        ((Dictionary<string,object>)document["launcher"])["renderer"]=retired;
                        File.WriteAllText(controls,Json.Encode(document));
                        Need(GameSettings.Load(folder,null).Renderer=="vulkan","Retired preference changed default");
                        Need(GameSettings.StartInfo(folder).EnvironmentVariables["RECOMP_D3D8_BACKEND"]=="vulkan","Inherited renderer leaked");
                    }
                    File.WriteAllText(controls,baseline);
                    var page=new SettingsPage(new ResourceDictionary(),folder,true);page.SelectTab(1);
                    var picker=Find<ComboBox>(page.View,"GraphicsRenderer");
                    Need(picker.Items.Count==2 && picker.SelectedIndex==0,"Unexpected renderer choices/default");
                    picker.SelectedIndex=1;Click(Find<Button>(page.View,"SettingsCancelButton"));
                    Need(GameSettings.Load(folder,null).Renderer=="vulkan","Cancel saved renderer");
                    foreach(int selection in new[]{1,0,1}) {
                        page=new SettingsPage(new ResourceDictionary(),folder,true);page.SelectTab(1);
                        picker=Find<ComboBox>(page.View,"GraphicsRenderer");picker.SelectedIndex=selection;
                        var save=Find<Button>(page.View,"SettingsSaveButton");Need(save.IsEnabled,"Renderer edit not dirty");Click(save);
                        string expected=GameSettings.Renderers[selection];
                        Need(GameSettings.Load(folder,null).Renderer==expected,"Renderer did not persist");
                        Need(GameSettings.StartInfo(folder).EnvironmentVariables["RECOMP_D3D8_BACKEND"]==expected,"Selected backend not passed to child");
                        var reopened=new SettingsPage(new ResourceDictionary(),folder,true);reopened.SelectTab(1);
                        Need(Find<ComboBox>(reopened.View,"GraphicsRenderer").SelectedIndex==selection,"Reopened selection changed");
                    }
                    var current=GameSettings.Load(folder,null);current.Sensitivity=.2;current.Width=1280;current.Height=720;current.Save();
                    Need(GameSettings.Load(folder,null).Renderer=="opengl","Unrelated save lost renderer");
                    string manifest=Core.PathIn(folder,LauncherPlatform.ManifestPath(folder));Directory.CreateDirectory(Path.GetDirectoryName(manifest));
                    Core.Write(manifest,Json.Encode(new{version="v1.0.0"}));
                    bool rejected=false;string rejection="";try{GameSettings.StartInfo(folder);}catch(Exception e){rejection=e.Message;rejected=e.Message.Contains("selected renderer");}
                    Need(rejected,"Older game did not reject unsupported OpenGL: "+rejection);
                    Need(GameSettings.Load(folder,null).Renderer=="opengl","Older game reset saved preference");
                    Core.Write(manifest,Json.Encode(new{version="v1.0.0",supported_renderers=new[]{"vulkan","opengl"}}));
                    Need(GameSettings.StartInfo(folder).EnvironmentVariables["RECOMP_D3D8_BACKEND"]=="opengl","Supported package rejected OpenGL");
                    File.WriteAllText(controls,baseline.Replace("\"renderer\":\"vulkan\"","\"renderer\":\"d3d11\""));
                    Core.Write(manifest,Json.Encode(new{renderer="gl"}));
                    Need(GameSettings.Load(folder,null).Renderer=="opengl","Legacy Mac default changed");
                    Need(GameSettings.StartInfo(folder).EnvironmentVariables["RECOMP_D3D8_BACKEND"]=="opengl","Legacy Mac failed to launch");
                } finally {Environment.SetEnvironmentVariable("RECOMP_D3D8_BACKEND",old);}
            });
            Test("console distinguishes healthy statistics, warnings and actual failures",()=>{
                string[] healthy={
                    "[PRESENT] backend=vulkan total=20700 guest=20700 interpolated=0 other=0 skipped=0 failed=0",
                    "[HLE-D3D8] shadow textures: 888858 binds, 42 cached, 39 uploads; skipped 0 format, 0 out of range, 0 create failed",
                    "[HLE-D3D8] shadow: 20806 swaps; skipped 0 program without layout, 0 unknown shader, 0 stride, 0 primitive, 0 failed; 87 off the swapping thread",
                    "[HLE-D3D8] shadow render targets: 64901 set, 0 to a scratch target, 0 failed",
                    "[DSOUND] output health: queue_full=0 invalid_pcm=0 allocation_failed=0 voice_failed=0 device_failed=0 opens=1",
                    "Errors=0; failures: 0; 0 errors; no failures; no exceptions",
                    "[WARN] Optional lookup failed; continuing", "[15:56:26.899] WARN [FILE] unhandled class 1",
                    "[INFO] Error reporting enabled", "Warning: connection interrupted; retrying",
                    "[UNIMPL] untranslated instruction REACHED: in al, dx (a no-op)",
                    "[TEXTURE-MODE] 4K; missing replacements use Classic.", "normal diagnostics"
                };
                string[] failures={
                    "[PRESENT] backend=vulkan total=300 failed=1", "[PRESENT] failed=10", "failed=0.5",
                    "[HLE-D3D8] shadow textures: 0 format, 1 create failed", "[DSOUND] output health: voice_failed=0 device_failed=1",
                    "[PRESENT] failed=0; renderer initialization failed", "0 errors; 2 failures", "no errors previously; device failed",
                    "[APU] waveOutOpen failed (error 11)", "[POSIX-FILE] open Data/pak/overlay.pak failed: No such file or directory (errno 2)",
                    "[FILE] -> 0xC0000034 FAILED", "VK_ERROR_DEVICE_LOST", "Unhandled exception: device disconnected",
                    "[ERROR] Device unavailable; failed=0", "[RHI] ERROR: cannot create device", "Fatal: renderer stopped", "[CRITICAL] Device lost"
                };
                foreach(string prefix in new[]{"","[OUT] ","[ERR] "}) {
                    foreach(string line in healthy)Need(!GameLogTail.IsError(prefix+line),"Healthy/warning line shown as an error: "+prefix+line);
                    foreach(string line in failures)Need(GameLogTail.IsError(prefix+line),"Actual error hidden: "+prefix+line);
                }
                Need(!GameLogTail.IsError(null)&&!GameLogTail.IsError("  "),"Empty input classified as an error");
            });
            Test("console severity colors preserve original selectable text",ConsolePresentation);
            Test("Home texture and game status rows do not overlap",HomeStatusLayout);
            Test("console tails live shared files, preserves UTF8 and separates errors",()=>{
                string folder=Path.Combine(root,"console");Directory.CreateDirectory(folder);
                var tail=new GameLogTail(folder);tail.Poll();Need(tail.Text(false)=="","Missing log should be empty");
                string session=GameSessions.Begin(folder,"20261118-120000-000");
                string err=Core.PathIn(folder,LauncherPlatform.SessionLog("20261118-120000-000"));Directory.CreateDirectory(Path.GetDirectoryName(err));
                string output=Path.ChangeExtension(err,".out");
                using(var writer=new FileStream(output,FileMode.Create,FileAccess.Write,FileShare.ReadWrite)) {
                    byte[] bytes=System.Text.Encoding.UTF8.GetBytes("ready café\n");writer.Write(bytes,0,10);writer.Flush();tail.Poll();
                    writer.Write(bytes,10,bytes.Length-10);writer.Flush();tail.Poll();
                    Need(tail.Text(false).Contains("ready café"),"Split UTF8 damaged");
                }
                File.WriteAllText(err,"normal diagnostics\nError: test failure\n");tail.Poll();
                Need(tail.Text(true).Contains("test failure")&&!tail.Text(true).Contains("normal diagnostics"),"Stderr must not all be classified as errors");
                File.AppendAllText(err,"[PRESENT] failed=0\n[HLE-D3D8] 0 create failed\n[WARN] Optional lookup failed\n[PRESENT] failed=");tail.Poll();
                File.AppendAllText(err,"0");tail.Poll();Need(!tail.Text(true).Contains("[PRESENT]"),"Partial zero counter shown as an error");
                File.AppendAllText(err,"\n[PRESENT] failed=2\n");File.AppendAllText(output,"[ERROR] Device lost\n");tail.Poll();
                Need(tail.Text(true).Contains("[ERR] [PRESENT] failed=2")&&tail.Text(true).Contains("[OUT] [ERROR] Device lost"),"Failures from both pipes must remain visible");
                Need(!tail.Text(true).Contains("failed=0")&&!tail.Text(true).Contains("0 create failed")&&!tail.Text(true).Contains("Optional lookup"),"Non-errors leaked into filtered output");
                Need(tail.Text(false).Contains("failed=0")&&tail.Text(false).Contains("Optional lookup"),"Filtering must preserve the full log");
                tail.Clear();tail.Poll();Need(tail.Text(false)=="","Clear must not reread old lines");
                File.AppendAllText(output,"next line\n");tail.Poll();Need(tail.Text(false).Contains("next line"),"Live append missing");
                File.WriteAllText(output,"new\n");tail.Poll();Need(tail.Text(false).Contains("[OUT] new"),"Truncation not recovered");
                File.WriteAllText(output,new string('x',200000)+"\nlatest\n");tail.Poll();
                Need(tail.Text(false).Length<16000&&tail.Text(false).Contains("latest"),"Large log not bounded");
                GameSessions.CancelLaunch(folder,session);GameSessions.Begin(folder,"20261118-120001-000");tail.Poll();Need(!tail.Text(false).Contains("next line"),"Old session retained");
                using(var page=new ConsolePage(folder,true))Need(page.Output.IsReadOnly,"Console must be read only");
            });
            Test("main menu update notice follows version and selected channel",()=>{
                var release=new Release {Tag="v1.2.4",Channel="stable"};
                Need(GameUpdateNotice.Encode("v1.2.3",release,"stable",123)=="TSFP_GAME_UPDATE_V1 123 v1.2.3 v1.2.4\n","Newer release missing");
                Need(GameUpdateNotice.Encode("v1.2.4",release,"stable",123)=="","Current release advertised");
                Need(GameUpdateNotice.Encode("v1.3.0",release,"stable",123)=="","Downgrade advertised");
                Need(GameUpdateNotice.Encode("development",release,"stable",123)=="","Unknown local version advertised");
                Need(GameUpdateNotice.Encode("v1.2.3",release,"beta",123)=="","Wrong channel advertised");
                Need(GameUpdateNotice.Encode("v1.2.3",null,"stable",123)=="","Failed check advertised");
                release.Tag="v1.2.4-beta.1";release.Channel="beta";
                Need(GameUpdateNotice.Encode("v1.2.4-beta.0",release,"beta",123)!="","Preview upgrade missing");
                string installation=Path.Combine(root,"notice-install");Directory.CreateDirectory(installation);
                Core.Write(Core.PathIn(installation,LauncherPlatform.ManifestPath(installation)),Json.Encode(new {version="v1.2.3"}));
                release.Tag="v1.2.4";release.Channel="stable";GameUpdateNotice.Publish(installation,release,"stable");
                string published=File.ReadAllText(GameUpdateNotice.Path(installation));
                Need(published.StartsWith("TSFP_GAME_UPDATE_V1 ") && published.EndsWith(" v1.2.3 v1.2.4\n"),"Verified result not published");
                GameUpdateNotice.Publish(installation,null,"stable");
                Need(File.ReadAllText(GameUpdateNotice.Path(installation))=="","Failed check retained notice");
                string unwritable=Path.Combine(root,"notice-blocked");Directory.CreateDirectory(unwritable);
                File.WriteAllText(Path.Combine(unwritable,".launcher"),"Not a directory");
                GameUpdateNotice.Publish(unwritable,release,"stable"); // Optional notice failure must not block launch.
                GameUpdateNotice.Publish(root,null,"stable");
                Need(File.ReadAllText(GameUpdateNotice.Path(root))=="","Empty result did not clear old notice");
                var info=GameSettings.StartInfo(root);
                Need(info.EnvironmentVariables["TSFP_GAME_UPDATE_NOTICE"]==GameUpdateNotice.Path(root),"Notice path missing from launch");
                Need(info.EnvironmentVariables["TSFP_GAME_INSTALLED_VERSION"]==Core.InstalledVersion(root),"Installed version missing from launch");
            });
            Test("game texture preference survives launcher reload and detects concurrent edits",()=>{
                string folder=Path.Combine(root,"textures-game-save");Directory.CreateDirectory(folder);
                var model=GameSettings.Load(folder,null);model.Save();
                string preference=Core.PathIn(folder,LauncherPlatform.Settings(folder)[8]);
                File.WriteAllText(preference,"TSFP_TEXTURES_V1 1\n");
                Need(GameSettings.Load(folder,null).EnhancedTextures,"Game-saved ON did not reach launcher");
                Need(GameSettings.StartInfo(folder).EnvironmentVariables["TSFP_TEXTURE_MODE"]=="4k","Game-saved choice lost at launch");
                bool rejected=false;try {model.Save();}catch{rejected=true;}
                Need(rejected && File.ReadAllText(preference)=="TSFP_TEXTURES_V1 1\n","Stale launcher overwrote game preference");
                model=GameSettings.Load(folder,null);model.VerticalFov=70;model.Save();
                Need(GameSettings.Load(folder,null).EnhancedTextures,"Unrelated launcher save reset game choice");
                File.WriteAllText(preference,"TSFP_TEXTURES_V1 0\n");
                Need(!GameSettings.Load(folder,null).EnhancedTextures,"Game-saved OFF did not override legacy JSON");
                model=GameSettings.Load(folder,null);model.EnhancedTextures=true;model.Save();
                Need(File.ReadAllText(preference)=="TSFP_TEXTURES_V1 1\n","Launcher could not update shared preference");
                File.WriteAllText(preference,"TSFP_TEXTURES_V1 1 trailing");
                rejected=false;try {GameSettings.Load(folder,null);}catch{rejected=true;}
                Need(rejected && File.ReadAllText(preference).EndsWith("trailing"),"Malformed shared preference was rewritten");
            });
            Test("antivirus error codes respect the host and preserve unrelated IO failures",()=>{
                var native=new System.ComponentModel.Win32Exception(225,"localized detection");
                var io=new IOException("localized detection",unchecked((int)0x800700e2));
#if MACOS || LINUX
                Need(AntivirusErrors.Code(native)==0 && AntivirusErrors.Code(io)==0,"Windows detection codes leaked into a native host");
#else
                Need(AntivirusErrors.Code(native)==225 && AntivirusErrors.Code(io)==226,"Windows detection codes were lost");
#endif
                var denied=new UnauthorizedAccessException("access denied");
                try { AntivirusErrors.At("fixture",()=>{throw denied;}); }
                catch(Exception actual) { Need(ReferenceEquals(actual,denied),"Unrelated access failure was replaced"); }
                Need(RecoveryInfo.From(denied,false).Title!="Antivirus blocked a file","Permissions were diagnosed as antivirus");
            });
#if MACOS || LINUX
            Test("launcher fits small and scaled desktop work areas",()=>{
                foreach(var desktop in new[]{new Size(1280,800),new Size(1024,640),new Size(853,533),new Size(1920,1080)}) {
                    var client=NativeApplication.LauncherClientArea(desktop);
                    Need(client.Width+32<=desktop.Width&&client.Height+64<=desktop.Height,"Window exceeds desktop work area");
                    var layout=NativeApplication.LauncherLayoutArea(client);
                    Need(layout.Width>=999.9&&layout.Height>=719.9,"Layout fell below supported content size");
                    Need(Math.Abs(layout.Width/layout.Height-client.Width/client.Height)<0.001,"Layout would clip instead of scaling uniformly");
                }
            });
#endif
#if LINUX
            Test("launcher windows retain embedded icons",()=>{
                using(var resource=typeof(NativeApplication).Assembly.GetManifestResourceStream("launcher.ico")) {
                    if(resource==null) { Need(Environment.GetEnvironmentVariable("TSFP_TEST_REQUIRE_ICON")!="1","Required launcher icon was not embedded"); Console.WriteLine("Developer build without optional icon artwork."); return; }
                }
                foreach(var window in new Window[]{new NativeStartup(root,Array.Empty<string>()),
                    new NativeWindow(root,new[]{"--render-preview"}),new NativeLocationWindow(Array.Empty<string>())}) {
                    Need(window.Icon!=null,"Launcher window has no application icon");
                    using(var bytes=new MemoryStream()){window.Icon.Save(bytes);Need(bytes.Length>0,"Empty window icon");}
                    window.Close();
                }
            });
#endif
            Test("graphics controls persist across shared launcher hosts",()=>{
                string install=Path.Combine(root,"graphics-controls");Directory.CreateDirectory(install);
                foreach(int aa in new[]{2,1,0}) {
                    bool enabled=aa!=0;
                    var page=new SettingsPage(new ResourceDictionary(),install,true);page.SelectTab(1);
                    Find<ComboBox>(page.View,"MultisampleAntialiasing").SelectedItem=enabled?"8x":"Off";
                    Find<ComboBox>(page.View,"PostAntiAliasing").SelectedIndex=aa;
                    Find<ComboBox>(page.View,"Supersampling").SelectedItem=enabled?"200%":"100% (Off)";
                    Find<ComboBox>(page.View,"AnisotropicFiltering").SelectedItem=enabled?"16":"1";
                    Find<CheckBox>(page.View,"AmbientOcclusion").IsChecked=enabled;
                    Find<CheckBox>(page.View,"ShaderCache").IsChecked=enabled;
                    Find<CheckBox>(page.View,"FpsPingCounter").IsChecked=enabled;
                    Need(Find<Button>(page.View,"ClearShaderCache").IsEnabled,"Cache clear is unavailable");
                    Click(Find<Button>(page.View,"SettingsSaveButton"));
                    var saved=GameSettings.Load(install,null);
                    Need(saved.Msaa==(enabled?8:1) && saved.PostAntiAliasing==aa && saved.Smaa==(aa==2) && saved.EdgeSmoothing==(aa==1?1:0) && saved.Anisotropy==(enabled?16:1),"Graphics selection not saved");
                    Need(saved.Supersampling==(enabled?3:0),"Supersampling not saved");
                    Need(saved.AmbientOcclusion==(enabled?1:0) && saved.ShaderCache==enabled && saved.ShowCounter==enabled,"Graphics toggles not saved");
                    var reopened=new SettingsPage(new ResourceDictionary(),install,true);reopened.SelectTab(1);
                    Need(Convert.ToString(Find<ComboBox>(reopened.View,"MultisampleAntialiasing").SelectedItem)==(enabled?"8x":"Off"),"MSAA choice not restored");
                    Need(Convert.ToString(Find<ComboBox>(reopened.View,"Supersampling").SelectedItem)==(enabled?"200%":"100% (Off)"),"Supersampling choice not restored");
                    Need(Find<CheckBox>(reopened.View,"AmbientOcclusion").IsChecked==enabled && Find<CheckBox>(reopened.View,"FpsPingCounter").IsChecked==enabled,"Toggles not restored");
                }
            });

            Test("V-Sync saves independently of frame rate and variable refresh",()=>{
                string folder=Path.Combine(root,"vsync-controls");Directory.CreateDirectory(folder);
                var original=GameSettings.Load(folder,null);
                Need(!original.VSync,"Fresh installations must retain unsynchronized gameplay");
                foreach(bool value in new[]{true,false}) {
                    var page=new SettingsPage(new ResourceDictionary(),folder,true);
                    Find<CheckBox>(page.View,"VSync").IsChecked=value;
                    Need(Find<Button>(page.View,"SettingsSaveButton").IsEnabled,"V-Sync edit not dirty");
                    Click(Find<Button>(page.View,"SettingsSaveButton"));
                    var saved=GameSettings.Load(folder,null);
                    Need(saved.VSync==value && saved.NativeFps==original.NativeFps && saved.Vrr==original.Vrr,"V-Sync changed another timing setting");
                    var reopened=new SettingsPage(new ResourceDictionary(),folder,true);
                    Need(Find<CheckBox>(reopened.View,"VSync").IsChecked==value,"V-Sync checkbox not restored");
                    Find<CheckBox>(reopened.View,"VSync").IsChecked=!value;
                    Click(Find<Button>(reopened.View,"SettingsCancelButton"));
                    Need(GameSettings.Load(folder,null).VSync==value,"Cancel saved V-Sync");
                }
            });
#if MACOS || LINUX
            Test("native OpenGL needs its compiler but no Vulkan driver metadata",()=>{
                string folder=Path.Combine(root,"opengl-preflight");Directory.CreateDirectory(Path.Combine(folder,"Bin"));
                var hashes=new Dictionary<string,object>();
                foreach(var name in new[]{"Bin/libdxcompiler.dylib","Bin/libcrypto.3.dylib"}){
                    File.WriteAllText(Core.PathIn(folder,name),"library");hashes[name]=Core.Hash(Core.PathIn(folder,name));
                }
                // A stale/missing Vulkan installation must not prevent a deliberate GL launch.
                hashes["Bin/libvulkan.1.dylib"]=new string('a',64);hashes["Bin/libMoltenVK.dylib"]=new string('b',64);
                var manifest=new Dictionary<string,object>{{"vulkan_driver","unavailable"},{"files",hashes}};
                var env=NativeHost.PortableGpuEnvironment(folder,manifest,"opengl");
                Need(env.Count==1 && (string)env["DYLD_LIBRARY_PATH"]==Core.PathIn(folder,"Bin"),"GL selected Vulkan overrides or lost its compiler path");
                bool rejected=false;try{NativeHost.PortableGpuEnvironment(folder,manifest,"vulkan");}catch{rejected=true;}
                Need(rejected,"Vulkan accepted unavailable driver metadata");
                File.WriteAllText(Core.PathIn(folder,"Bin/libdxcompiler.dylib"),"changed");
                rejected=false;try{NativeHost.PortableGpuEnvironment(folder,manifest,"opengl");}catch{rejected=true;}
                Need(rejected,"GL bypassed compiler integrity checks");
                Need(!Directory.Exists(Path.Combine(folder,"Settings")),"Read-only preflight wrote settings");
            });
#endif
            SaveBackupChecks.Run(root,Test);
            Test("MapMaker Preview stays opt-in within the existing track picker",()=>{
                var stable=new Release {Tag="v0.7.2",Channel="stable",ChannelName="Stable"};
                var preview=new Release {Tag="v0.8.0-mapmaker.1",Channel="mapmaker",ChannelName="MapMaker Preview",IsPreview=true};
                var catalog=new[]{stable,preview};
                Need(GameChannels.Select(catalog,"stable")==stable && GameChannels.Select(catalog,"mapmaker")==preview,"MapMaker leaked into Stable selection");
                var picker=new GameChannelPickerPage();picker.SetReleases(catalog,"stable");
                Need(!picker.ShowingTracks && picker.Selected=="stable","Preview became the default");
                picker.Channel.SelectedIndex=1;picker.Track.SelectedItem=picker.Track.Items.Cast<GameChannelChoice>().Single(c=>c.Id=="mapmaker");
                Need(picker.Selected=="mapmaker" && picker.ShowingTracks,"Named MapMaker track missing");
                picker.Channel.SelectedIndex=0;Need(picker.Selected=="stable" && picker.LastPreview=="mapmaker","Returning to Stable changed track behavior");
                Need(GameChannels.CanInstall(stable,preview.Tag),"Stable return blocked by the newer Preview version");
                Need(GameUpdateNotice.Encode(stable.Tag,preview,"stable",123)=="","Stable game advertised the Preview");
            });
            MapTransferChecks.Run(root,Test);
            Test("save manager lists MapMaker maps and only exports valid ones",()=>{
                string folder=MapTransferChecks.Fixture(root,"maps-page");string saves=Core.PathIn(folder,LauncherPlatform.Saves(folder));
                string dir=Path.Combine(saves,"UserData","45410066",MapTransfer.DirectoryName("MapMaker: Arena"));Directory.CreateDirectory(dir);
                File.WriteAllBytes(Path.Combine(dir,"anicemap.mkr"),MapTransferChecks.Map("Arena",12));File.WriteAllBytes(Path.Combine(dir,"SaveMeta.xbx"),System.Text.Encoding.Unicode.GetBytes("﻿Name=MapMaker: Arena\r\n"));
                var page=new SavesPage(folder,false);var maps=Find<ComboBox>(page.View,"MapChoices");
                Need(maps.Items.Count==1 && ((MapEntry)maps.SelectedItem).Name=="Arena" && page.ExportMap.IsEnabled,"Map list or export action missing");
                Need(Find<TextBlock>(page.View,"MapDetails").Text.Contains("12 pieces"),"Map details missing");
                Need(!Shown(page.IncludeMapMusic),"Stock map showed a music export option");
                File.WriteAllBytes(Path.Combine(dir,"anicemap.mkr"),MapTransferChecks.MusicalMap("Arena","song.wav"));page.Reload();
                Need(Shown(page.IncludeMapMusic),"Custom music export option missing");
                File.WriteAllBytes(Path.Combine(dir,"anicemap.mkr"),MapTransferChecks.Map("Arena",12));page.Reload();
                Need(!Shown(page.IncludeMapMusic),"Music export option stayed visible after switching to stock music");
                string picked=null;page.PickMapExportFile=name=>{picked=name;return System.Threading.Tasks.Task.FromResult<string>(null);};
                Click(page.ExportMap);Need(picked=="Arena.tsmap" && !Directory.Exists(Core.PathIn(folder,MapTransfer.ExportFolder)),"Cancelled export wrote a file");
                Click(page.ImportMap);Need(Find<TextBlock>(page.View,"SaveManagerStatus").Text.Contains("not available"),"Import without a picker not explained");
                var preview=new SavesPage(folder,true);Need(Find<ComboBox>(preview.View,"MapChoices").Items.Count==0,"Preview listed real maps");
                File.WriteAllBytes(Path.Combine(dir,"anicemap.mkr"),new byte[100]);page.Reload();Need(!page.ExportMap.IsEnabled && Find<TextBlock>(page.View,"MapDetails").Text.Contains("cannot be exported"),"Damaged map offered for export");
            });
            MusicLibraryChecks.Run(root,Test);
            Test("save manager lists imported music and confirms removal",()=>{
                string folder=MusicLibraryChecks.Fixture(root,"music-page");
                var page=new SavesPage(folder,false);var tracks=Find<ComboBox>(page.View,"MusicChoices");
                Need(tracks.Items.Count==0 && !page.RemoveMusic.IsEnabled && Find<TextBlock>(page.View,"MusicDetails").Text.Contains("No imported music"),"Empty music folder not explained");
                Click(page.ImportMusic);Need(Find<TextBlock>(page.View,"SaveManagerStatus").Text.Contains("not available"),"Import without a picker not explained");
                bool asked=false;page.PickMusicFiles=()=>{asked=true;return System.Threading.Tasks.Task.FromResult<string[]>(null);};
                Click(page.ImportMusic);Need(asked && !Directory.Exists(MusicLibrary.Folder(folder)),"Cancelled music import wrote a folder");
                Directory.CreateDirectory(MusicLibrary.Folder(folder));
                File.WriteAllBytes(Path.Combine(MusicLibrary.Folder(folder),"Theme.wav"),MusicLibraryChecks.Wav());File.WriteAllBytes(Path.Combine(MusicLibrary.Folder(folder),"Boss.mp3"),MusicLibraryChecks.Mp3(true));
                File.WriteAllText(Path.Combine(MusicLibrary.Folder(folder),"readme.txt"),"not music");
                page.Reload();
                Need(tracks.Items.Count==2 && ((MusicTrack)tracks.SelectedItem).Name=="Boss.mp3" && page.RemoveMusic.IsEnabled,"Music list or removal action missing");
                Need(Find<TextBlock>(page.View,"MusicDetails").Text.Contains("MP3"),"Track details missing");
                string recycled=null;page.RecycleMusic=p=>{recycled=p;};
                Click(page.RemoveMusic);Need(Find<Button>(page.View,"ConfirmMusicRemove")!=null,"Removal did not ask for confirmation");
                Click(Find<Button>(page.View,"CancelMusicRemove"));Need(recycled==null && File.Exists(Path.Combine(MusicLibrary.Folder(folder),"Boss.mp3")),"Cancelled removal changed music");
                var preview=new SavesPage(folder,true);Need(Find<ComboBox>(preview.View,"MusicChoices").Items.Count==0,"Preview listed real music");
                Click(preview.ImportMusic);Need(Find<TextBlock>(preview.View,"SaveManagerStatus").Text.Contains("Preview"),"Preview import not explained");
            });
            Test("complete language packs save, cancel, launch and restore English",()=>{
                string folder=Path.Combine(root,"languages");Directory.CreateDirectory(folder);
                File.WriteAllText(Path.Combine(folder,"BUILD.json"),"{\"language_packs\":true}");
                string pak=Core.PathIn(folder,"Data/pak");Directory.CreateDirectory(pak);
                foreach(string suffix in new[]{"e","f","g","i","s"})File.WriteAllText(Path.Combine(pak,"sounds_"+suffix+".pak"),"P5CK fixture "+suffix);
                var before=Directory.GetFiles(pak).ToDictionary(f=>f,File.ReadAllBytes);
                var page=new SettingsPage(new ResourceDictionary(),folder,true);page.SelectTab(3);
                var picker=Find<ComboBox>(page.View,"LanguagePack");var save=Find<Button>(page.View,"SettingsSaveButton");
                Need(picker.Items.Count==5 && picker.SelectedIndex==0,"Language default or choices differ");
                picker.SelectedIndex=1;Click(Find<Button>(page.View,"SettingsCancelButton"));
                Need(!File.Exists(Core.PathIn(folder,LauncherPlatform.Settings(folder)[0])),"Cancelled language was saved");
                foreach(int i in new[]{1,2,3,4,0}) {
                    picker.SelectedIndex=i;Click(save);
                    Need(!save.IsEnabled,"Language draft remains dirty");
                    Need(GameSettings.Load(folder,null).LanguagePack==GameSettings.LanguagePacks[i],"Language did not round trip");
                    var info=GameSettings.StartInfo(folder);
                    Need(info.EnvironmentVariables["TSFP_GAME_LANGUAGE"]==GameSettings.LanguagePacks[i],"Launch lost selected language");
                    picker.SelectedIndex=(i+1)%5;Need(save.IsEnabled,"Language edit did not enable Save");
                    picker.SelectedIndex=i;Need(!save.IsEnabled,"Reverted language remains dirty");
                }
                var reopened=new SettingsPage(new ResourceDictionary(),folder,true);
                Need(Find<ComboBox>(reopened.View,"LanguagePack").SelectedIndex==0,"Return to English was not retained");
                foreach(var entry in before)Need(File.ReadAllBytes(entry.Key).SequenceEqual(entry.Value),"Language selection changed original pack bytes");
            });
            Test("language launch rejects missing packs and unsupported game versions",()=>{
                string folder=Path.Combine(root,"language-errors");Directory.CreateDirectory(folder);
                var model=GameSettings.Load(folder,null);model.LanguagePack="fr";model.Save();
                bool rejected=false;try{GameSettings.StartInfo(folder);}catch(Exception e){rejected=e.Message.Contains("missing");}
                Need(rejected,"Missing French archive was silently ignored");
                string pak=Core.PathIn(folder,"Data/pak/sounds_f.pak");Directory.CreateDirectory(Path.GetDirectoryName(pak));File.WriteAllText(pak,"invalid");
                rejected=false;try{GameSettings.StartInfo(folder);}catch(Exception e){rejected=e.Message.Contains("invalid");}
                Need(rejected && File.ReadAllText(pak)=="invalid","Invalid pack was accepted or modified");
                File.WriteAllText(pak,"P5CK fixture");File.WriteAllText(Core.PathIn(folder,"BUILD.json"),"{\"version\":\"v0.4.0\",\"auto_display_resolution\":true}");
                Need(GameSettings.Load(folder,null).LanguagePack=="fr","Older release erased saved choice");
                rejected=false;try{GameSettings.StartInfo(folder);}catch(Exception e){rejected=e.Message.Contains("Update the game");}
                Need(rejected,"Old game silently ignored language choice");
                model=GameSettings.Load(folder,null);model.LanguagePack="en";model.Save();
                Need(GameSettings.StartInfo(folder).EnvironmentVariables["TSFP_GAME_LANGUAGE"]=="en","English failed on an older game");
            });
            Test("language preferences retain concurrent edits and reject unknown codes",()=>{
                string folder=Path.Combine(root,"language-conflict");Directory.CreateDirectory(folder);
                var model=GameSettings.Load(folder,null);model.Save();var concurrent=GameSettings.Load(folder,null);concurrent.LanguagePack="de";concurrent.Save();
                model.LanguagePack="es";bool rejected=false;try{model.Save();}catch{rejected=true;}
                Need(rejected && GameSettings.Load(folder,null).LanguagePack=="de","Concurrent language was overwritten");
                string file=Core.PathIn(folder,LauncherPlatform.Settings(folder)[0]);
                string bad=File.ReadAllText(file).Replace("\"de\"","\"../fr\"");File.WriteAllText(file,bad);
                rejected=false;try{GameSettings.Load(folder,null);}catch{rejected=true;}
                Need(rejected && File.ReadAllText(file)==bad,"Invalid language was accepted or rewritten");
            });
            Test("save manager lists dated restore points and requires restore confirmation",()=>{
                string folder=Path.Combine(root,"saves-page");Directory.CreateDirectory(folder);
                string saves=Core.PathIn(folder,LauncherPlatform.Saves(folder));Directory.CreateDirectory(saves);File.WriteAllText(Path.Combine(saves,"profile"),"original");
                var backup=SaveBackups.Create(folder,"Manual",null,System.Threading.CancellationToken.None);File.WriteAllText(Path.Combine(saves,"profile"),"current");
                var page=new SavesPage(folder,false);
                Need(Find<Button>(page.View,"ChooseSaveFolder")!=null && Find<Button>(page.View,"DefaultSaveFolder")!=null,"Save location controls missing");
                Need(Find<TextBlock>(page.View,"ActiveSaveLocation").Text.Contains(saves),"Active save folder missing");
                Click(Find<Button>(page.View,"DefaultSaveFolder"));
                Need(Find<Button>(page.View,"UseSaveLocation")!=null && Find<Button>(page.View,"CopySaveLocation")!=null,"Folder selection must offer use or copy");
                Click(Find<Button>(page.View,"CancelSaveLocation"));
                Need(page.Choices.Items.Count==1 && ((SaveBackup)page.Choices.SelectedItem).Id==backup.Id && page.Restore.IsEnabled,"Backup list or restore selection missing");
                Click(page.Restore);Need(Find<Button>(page.View,"ConfirmSaveRestore")!=null,"Restore did not ask for confirmation");
                Click(Find<Button>(page.View,"CancelSaveRestore"));Need(File.ReadAllText(Path.Combine(saves,"profile"))=="current","Cancelled restore changed saves");
                var preview=new SavesPage(folder,true);Click(preview.Backup);Need(SaveBackups.List(folder).Length==1,"Preview created a real backup");
            });
            Test("texture verification reports missing and changed parts without modifying custom files",()=>{
                string folder=Path.Combine(root,"texture-health");Directory.CreateDirectory(Path.Combine(folder,"Textures"));
                string texture=Core.PathIn(folder,"Textures/0123456789abcdef.dds"),meta=Path.ChangeExtension(texture,".json");
                File.WriteAllText(texture,"texture fixture");File.WriteAllText(meta,"metadata fixture");File.WriteAllText(Core.PathIn(folder,"Textures/custom.dds"),"custom");
                var pack=new TextureRelease {Version="0.1.0-beta.1",Count=2};pack.Parts.Add(new Release{AssetName="textures-001.zip",Size=111});pack.Parts.Add(new Release{AssetName="textures-002.zip",Size=222});
                pack.Files.Add("textures-001.zip",new Dictionary<string,string>{{Path.GetFileName(texture),Core.Hash(texture)},{Path.GetFileName(meta),Core.Hash(meta)}});
                pack.Files.Add("textures-002.zip",new Dictionary<string,string>{{"fedcba9876543210.dds",Core.Hash(texture)},{"fedcba9876543210.json",Core.Hash(meta)}});
                var report=TextureDownload.Verify(folder,pack,System.Threading.CancellationToken.None);
                Need(report.Matched==2 && report.Missing==2 && report.Changed==0 && report.DownloadBytes==222,"Missing-file verification or remaining size differs");
                File.WriteAllText(texture,"edited");report=TextureDownload.Verify(folder,pack,System.Threading.CancellationToken.None);
                Need(report.Changed==1 && report.DownloadBytes==333 && File.ReadAllText(texture)=="edited" && File.ReadAllText(Core.PathIn(folder,"Textures/custom.dds"))=="custom","Verification changed files or missed modified content");
                Core.Write(Core.PathIn(folder,".launcher/texture-pack.json"),"{\"version\":\"0.1.0-beta.1\"}");
                var page=new SettingsPage(new ResourceDictionary(),folder,true);page.SelectTab(1);
                var details=Find<TextBlock>(page.View,"TexturePackDetails");Need(details.Text.Contains("Installed pack: 0.1.0-beta.1") && details.Text.Contains("Original textures"),"Installed version or saved mode missing");
                Find<CheckBox>(page.View,"EnhancedTextures").IsChecked=true;Need(details.Text.Contains("unsaved changes"),"Unsaved texture selection not identified");
                Click(Find<Button>(page.View,"SettingsSaveButton"));Need(details.Text.Contains("Next launch (saved): Enhanced textures (Beta)") && !details.Text.Contains("unsaved changes"),"Saved texture mode not refreshed");
                Click(Find<Button>(page.View,"VerifyTexturePack"));Need(Find<TextBlock>(page.View,"TexturePackStatus").Text.Contains("Preview only"),"Preview verification performed live work");
                Core.Write(Core.PathIn(folder,".launcher/texture-pack.json"),"broken receipt");
                Need(TextureDownload.InstalledVersion(folder).Contains("attention") && File.ReadAllText(Core.PathIn(folder,".launcher/texture-pack.json"))=="broken receipt","Malformed receipt blocked settings or was overwritten");
                Core.Write(Core.PathIn(folder,".launcher/texture-pack.json"),new string('x',5000));Need(TextureDownload.InstalledVersion(folder).Contains("attention"),"Damaged receipt blocked settings or hid the error");
            });
            Test("Preview groups named feature tracks and remembers the selected test across Stable",()=>{
                var picker=new GameChannelPickerPage();int changes=0;picker.Changed+=()=>changes++;
                var releases=new[]{new Release {Tag="v0.4.0-beta.1",Channel="beta",ChannelName="Beta"},
                    new Release {Tag="v0.4.0-story-coop.1",Channel="story-coop",ChannelName="Story Co-op Preview"}};
                picker.SetReleases(releases,"stable","story-coop");
                Need(picker.Channel.Items.Count==2&&picker.Selected=="stable"&&!picker.ShowingTracks&&changes==0,"Top-level channels must be Stable and Preview only");
                picker.Channel.SelectedIndex=1;
                Need(picker.ShowingTracks&&picker.Selected=="story-coop"&&changes==1,"Preview did not restore the remembered feature track");
                Need(picker.Track.Items.Cast<GameChannelChoice>().Select(c=>c.Name).SequenceEqual(new[]{"Beta","Story Co-op"}),"Named tests were not grouped under Preview");
                picker.Track.SelectedItem=picker.Track.Items.Cast<GameChannelChoice>().First(c=>c.Id=="beta");
                Need(picker.Selected=="beta"&&changes==2,"Beta did not select its own track");
                picker.Channel.SelectedIndex=0;picker.Channel.SelectedIndex=1;
                Need(picker.Selected=="beta"&&changes==4,"Switching through Stable lost the selected preview track");
                picker.SetReleases(new Release[0],"story-coop");
                Need(picker.Selected=="story-coop"&&picker.ShowingTracks&&changes==4,"Unavailable tracks must remain selected without triggering checks");
                picker.SetEnabled(false);Need(!picker.Channel.IsEnabled&&!picker.Track.IsEnabled,"Busy state must lock both selectors");
            });
            Test("game channels select independent series and permit explicit return to Stable",()=>{
                var records=new[]{ChannelRecord("v0.4.1"),ChannelRecord("v0.5.0-story-coop.2",true),ChannelRecord("v0.6.0-other.8",true),ChannelRecord("v0.5.0-beta.1",true),ChannelRecord("v0.3.1-alpha.2",true),ChannelRecord("v0.6.0-preview.99",true)};
                var releases=ReleaseClient.GameVersions(Json.Encode(records)).Releases;
                Need(GameChannels.Select(releases,"story-coop").Tag=="v0.5.0-story-coop.2","Experiment escaped its channel");
                Need(GameChannels.Select(releases,"beta").Tag=="v0.5.0-beta.1","Beta absorbed experiments");
                var stable=GameChannels.Select(releases,"stable");Need(stable.Tag=="v0.4.1","Stable absorbed preview");
                Need(GameChannels.CanInstall(stable,"v0.5.0-story-coop.2"),"Returning to Stable must allow a lower version");
                Need(!GameChannels.CanInstall(stable,"v0.4.2"),"Same-channel downgrade must remain explicit history selection");
                Need(releases.Any(r=>r.Tag=="v0.3.1-alpha.2"&&r.Channel=="legacy"&&r.ChannelName=="Legacy Preview"),"Historical alpha was relabeled Beta");
                Need(releases.Any(r=>r.Tag=="v0.6.0-preview.99"&&r.Channel=="legacy"),"Historical preview was relabeled Beta");
                Need(!GameChannels.Choices(releases,"beta").Any(c=>c.Id=="legacy"),"Legacy versions must stay in history, outside testing tracks");
                Need(GameChannels.Select(releases,"withdrawn")==null,"Missing experiment must not substitute Stable");
                Need(GameChannels.Select(releases,"legacy").Channel=="legacy","Exact legacy selection was redirected to Beta");
                Need(GameChannels.Choices(releases,"withdrawn").Any(c=>c.Id=="withdrawn"),"Unavailable selected channel was lost");
            });
            Test("Story co-op beta joins its existing track while retaining exact tag metadata",()=>{
                var record=ChannelRecord("v0.5.0-story-coop-beta.1",true);
                var metadata=new Dictionary<string,object>{{"schema",1},{"channel","story-coop-beta"},{"name","Story Co-op Beta Preview"},{"source_commit",new string('a',40)},{"minimum_launcher","1.3.0"}};
                record["body"]="<!-- tsfp-release "+Json.Encode(metadata)+" -->\nBeta notes";
                var releases=ReleaseClient.GameVersions(Json.Encode(new[]{record,ChannelRecord("v0.4.0-story-coop.1",true),ChannelRecord("v0.5.0-beta.1",true),ChannelRecord("v0.6.0-other-beta.1",true)})).Releases;
                var selected=GameChannels.Select(releases,"story-coop");
                Need(selected.Tag=="v0.5.0-story-coop-beta.1"&&selected.Channel=="story-coop"&&selected.ChannelName=="Story Co-op Preview","Beta was split from the existing Story track");
                Need(GameChannels.Select(releases,"story-coop-beta")==selected,"Saved beta track did not resolve to Story co-op");
                var choices=GameChannels.Choices(releases,"story-coop-beta");
                Need(choices.Count(c=>c.Id=="story-coop")==1&&!choices.Any(c=>c.Id=="story-coop-beta"),"Duplicate Story tracks were offered");
                Need(GameChannels.Select(releases,"beta").Tag=="v0.5.0-beta.1"&&GameChannels.Select(releases,"other-beta").Tag=="v0.6.0-other-beta.1","Unrelated beta tracks were merged");
                Need(GameChannels.FromTag(selected.Tag)=="story-coop"&&!GameChannels.CanInstall(selected,selected.Tag),"Installed beta identity was lost");
                metadata["channel"]="story-coop";record["body"]="<!-- tsfp-release "+Json.Encode(metadata)+" -->";
                Need(ReleaseClient.GameVersions(Json.Encode(new[]{record})).Releases.Length==0,"Alias accepted metadata that did not match its immutable tag");
            });
            Test("Story beta preferences migrate without writing on read or losing unrelated settings",()=>{
                string folder=Path.Combine(root,"story-beta-channels");Directory.CreateDirectory(folder);
                string path=Core.PathIn(folder,".launcher/preferences.json");
                Core.Write(path,Json.Encode(new {game_channel="story-coop-beta",game_preview_track="story-coop-beta",launcher_preview=true,custom="keep"}));
                string original=File.ReadAllText(path);
                Need(GameChannels.Read(folder)=="story-coop"&&GameChannels.ReadPreviewTrack(folder)=="story-coop"&&File.ReadAllText(path)==original,"Reading beta preferences changed the file or lost its track");
                GameChannels.Save(folder,"story-coop-beta");var prefs=Json.Object(File.ReadAllText(path));
                Need(Json.String(prefs,"game_channel")=="story-coop"&&Json.String(prefs,"game_preview_track")=="story-coop"&&Json.String(prefs,"custom")=="keep"&&SelfUpdate.PreviewChannel(folder),"Migrating Story beta lost preferences");
                GameChannels.Save(folder,"stable","story-coop-beta");
                Need(GameChannels.Read(folder)=="stable"&&GameChannels.ReadPreviewTrack(folder)=="story-coop","Stable lost the remembered Story track");
            });
            Test("game preview preferences migrate without enrolling launcher previews or losing unrelated preferences",()=>{
                string folder=Path.Combine(root,"channels");Directory.CreateDirectory(folder);
                Need(GameChannels.Read(folder)=="stable","Fresh installs must use Stable");
                string path=Core.PathIn(folder,".launcher/preferences.json");
                Core.Write(path,Json.Encode(new {preview=true,custom="keep"}));
                Need(GameChannels.Read(folder)=="beta"&&!SelfUpdate.PreviewChannel(folder),"Old Preview must migrate to Beta without enrolling launcher previews");
                Core.Write(path,Json.Encode(new {game_channel="preview",game_preview_track="preview",custom="keep"}));
                Need(GameChannels.Read(folder)=="beta"&&GameChannels.ReadPreviewTrack(folder)=="beta","Explicit general-preview preferences were not migrated");
                Core.Write(path,Json.Encode(new {game_channel="stable",game_preview_track="preview",custom="keep"}));
                Need(GameChannels.Read(folder)=="stable"&&GameChannels.ReadPreviewTrack(folder)=="beta","Stable must retain a migrated Beta track");
                GameChannels.Save(folder,"story-coop");var prefs=Json.Object(File.ReadAllText(path));
                Need(GameChannels.Read(folder)=="story-coop"&&GameChannels.ReadPreviewTrack(folder)=="story-coop"&&Json.String(prefs,"custom")=="keep"&&!Json.Flag(prefs,"preview"),"Channel save lost preferences");
                GameChannels.Save(folder,"stable");
                Need(GameChannels.Read(folder)=="stable"&&GameChannels.ReadPreviewTrack(folder)=="story-coop","Stable lost the remembered preview track");
                bool rejected=false;try{GameChannels.Save(folder,"../outside");}catch(InvalidDataException){rejected=true;}Need(rejected,"Unsafe channel ID accepted");
            });
            Test("release channel metadata is checked and hidden from visible notes",()=>{
                var record=ChannelRecord("v0.5.0-story-coop.1",true);
                var metadata=new Dictionary<string,object>{{"schema",1},{"channel","story-coop"},{"name","Story Co-op Preview"},{"source_commit",new string('a',40)},{"minimum_launcher","1.3.0"}};
                record["body"]="<!-- tsfp-release "+Json.Encode(metadata)+" -->\nHuman release notes";
                var release=ReleaseClient.GameVersions(Json.Encode(new[]{record})).Releases.Single();
                Need(release.ChannelName=="Story Co-op Preview"&&release.MinimumLauncher=="1.3.0"&&!release.Notes.Contains("tsfp-release"),"Metadata was lost or displayed");
                record["body"]="<!-- tsfp-release {bad json} -->";
                Need(ReleaseClient.GameVersions(Json.Encode(new[]{record})).Releases.Length==0,"Malformed metadata was accepted");
                metadata["channel"]="other";record["body"]="<!-- tsfp-release "+Json.Encode(metadata)+" -->";
                Need(ReleaseClient.GameVersions(Json.Encode(new[]{record})).Releases.Length==0,"Mismatched metadata was accepted");
            });
            Test("optional texture beta toggle saves a launch preference without changing textures",()=>{
                string folder=Path.Combine(root,"textures-toggle");Directory.CreateDirectory(Path.Combine(folder,"Textures"));
                string texture=Path.Combine(folder,"Textures/0123456789abcdef.dds");File.WriteAllText(texture,"untouched texture fixture");
                var page=new SettingsPage(new ResourceDictionary(),folder,true);page.SelectTab(1);
                var toggle=Find<CheckBox>(page.View,"EnhancedTextures");
                Need(toggle.IsChecked==false && Convert.ToString(toggle.Content).Contains("Beta"),"Classic default or Beta label missing");
                Need(!Find<Button>(page.View,"DownloadTexturePack").IsEnabled,"Download needs a checked manifest first");
                Need(Find<CheckBox>(page.View,"TextureUpdateChecks").IsChecked==false,"Fresh install unexpectedly opted in");
                Click(Find<Button>(page.View,"CheckTexturePack"));
                Need(Find<TextBlock>(page.View,"TexturePackStatus").Text.Contains("Preview only"),"Preview initiated a network check");
                Need(Find<TextBlock>(page.View,"EnhancedTexturesHint").Text.Contains("incomplete"),"Missing beta limitation");
                toggle.IsChecked=true;Click(Find<Button>(page.View,"SettingsCancelButton"));
                Need(!Directory.Exists(Path.Combine(folder,"Settings")),"Cancelled texture draft was saved");
                foreach(bool enabled in new[]{true,false}) {
                    toggle.IsChecked=enabled;Click(Find<Button>(page.View,"SettingsSaveButton"));
                    Need(GameSettings.Load(folder,null).EnhancedTextures==enabled,"Texture preference did not persist");
                    Need(GameSettings.StartInfo(folder).EnvironmentVariables["TSFP_TEXTURE_MODE"]==(enabled?"4k":"classic"),"Runtime texture mode differs from saved choice");
                    Need(File.ReadAllText(texture)=="untouched texture fixture","Toggle modified texture assets");
                    var reopened=new SettingsPage(new ResourceDictionary(),folder,true);reopened.SelectTab(1);
                    Need(Find<CheckBox>(reopened.View,"EnhancedTextures").IsChecked==enabled,"Reopened toggle lost saved choice");
                }
                var saved=GameSettings.Load(folder,null);saved.EnhancedTextures=true;saved.NativeFps=120;saved.Save();
                saved=GameSettings.Load(folder,null);saved.VerticalFov=70;saved.Save();
                Need(GameSettings.Load(folder,null).EnhancedTextures && GameSettings.Load(folder,null).NativeFps==120,"Unrelated save reset preferences");
            });
            Test("texture preference works without a pack and rejects malformed saved choices",()=>{
                string folder=Path.Combine(root,"textures-no-pack");Directory.CreateDirectory(folder);
                var model=GameSettings.Load(folder,null);model.EnhancedTextures=true;model.Save();
                Need(GameSettings.StartInfo(folder).EnvironmentVariables["TSFP_TEXTURE_MODE"]=="4k","Missing pack blocked selection instead of runtime fallback");
                Need(!Directory.Exists(Path.Combine(folder,"Textures")),"Saving tried to install textures");
                string controls=Core.PathIn(folder,LauncherPlatform.Settings(folder)[0]);
                var doc=Json.Object(File.ReadAllText(controls));((Dictionary<string,object>)doc["launcher"])["enhanced_textures"]="yes";
                string invalid=Json.Encode(doc);File.WriteAllText(controls,invalid);bool rejected=false;
                try {GameSettings.Load(folder,null);}catch{rejected=true;}
                Need(rejected && File.ReadAllText(controls)==invalid,"Malformed preference was accepted or rewritten");
            });
            Test("saved settings disable Save until a persisted draft changes",()=>{
                string folder=Path.Combine(root,"save-button");Directory.CreateDirectory(folder);
                var page=new SettingsPage(new ResourceDictionary(),folder,true);
                var save=Find<Button>(page.View,"SettingsSaveButton");int saves=0;page.Saved+=()=>saves++;
                Click(save);Need(!save.IsEnabled && saves==1,"Successful save did not disable Save");
                Click(save);Need(saves==1,"Disabled Save rewrote settings");
                for(int tab=0;tab<3;tab++){page.SelectTab(tab);Need(!save.IsEnabled,"Tab navigation enabled Save");}
                var flags=System.Reflection.BindingFlags.Instance|System.Reflection.BindingFlags.NonPublic;
                Func<string,object> field=name=>page.GetType().GetField(name,flags).GetValue(page);
                foreach(string name in new[]{"sensitivity","width","height","discordId"}) {
                    var input=(TextBox)field(name);string before=input.Text;
                    input.Text=before+"0";Need(save.IsEnabled,name+" did not enable Save");
                    input.Text=before;Need(!save.IsEnabled,name+" reverted draft remained dirty");
                }
                foreach(string name in new[]{"enabled","invert","fullscreen","vrr","fps","skipSplashes","discordEnabled","enhancedTextures"}) {
                    var check=(CheckBox)field(name);bool? before=check.IsChecked;
                    check.IsChecked=before!=true;Need(save.IsEnabled,name+" did not enable Save");
                    check.IsChecked=before;Need(!save.IsEnabled,name+" reverted draft remained dirty");
                }
                foreach(string name in new[]{"device","scale","filtering","frameRate"}) {
                    var choice=(ComboBox)field(name);int before=choice.SelectedIndex;
                    choice.SelectedIndex=(before+1)%choice.Items.Count;Need(save.IsEnabled,name+" did not enable Save");
                    choice.SelectedIndex=before;Need(!save.IsEnabled,name+" reverted draft remained dirty");
                }
                var fov=(Slider)field("fov");double original=fov.Value;
                fov.Value=original+1;Need(save.IsEnabled,"FOV did not enable Save");
                fov.Value=original;Need(!save.IsEnabled,"Reverted FOV remained dirty");
                var automatic=(CheckBox)field("textureUpdates");automatic.IsChecked=automatic.IsChecked!=true;
                Need(!save.IsEnabled,"Immediate texture-check preference enabled deferred Save");
                var inputSensitivity=(TextBox)field("sensitivity");string valid=inputSensitivity.Text;
                inputSensitivity.Text="invalid";Click(save);
                Need(save.IsEnabled && saves==1,"Failed validation disabled Save or reported success");
                inputSensitivity.Text=valid;Need(!save.IsEnabled,"Restored saved input remained dirty");
                page.SelectTab(0);var binding=All(page.View).OfType<Button>().First(b=>Tip(b)==GameSettings.Labels[0]+", binding 1");
                Click(binding);Click(All(page.View).OfType<Button>().Single(b=>Convert.ToString(b.Content)=="Clear binding"));
                Need(save.IsEnabled,"Binding change did not enable Save");Click(save);
                Need(!save.IsEnabled && saves==2 && GameSettings.Load(folder,null).Binding(0)[0]=="none","Binding save did not disable Save or persist");
                Click(All(page.View).OfType<Button>().Single(b=>Convert.ToString(b.Content)=="Restore default controls"));
                Click(All(page.View).OfType<Button>().Single(b=>Convert.ToString(b.Content)=="Restore defaults"));
                Need(save.IsEnabled,"Restoring default controls did not enable Save");Click(save);
                Need(!save.IsEnabled && saves==3,"Saving defaults did not disable Save");
                string controls=Core.PathIn(folder,LauncherPlatform.Settings(folder)[0]);
                string external=File.ReadAllText(controls)+" ";File.WriteAllText(controls,external);
                fov.Value=original+2;Click(save);
                Need(save.IsEnabled && saves==3 && File.ReadAllText(controls)==external,"Conflicting save disabled retry or overwrote external settings");
            });
            Test("startup texture requests wait for the initial game check",()=>{
                string folder=Path.Combine(root,"startup-textures");Directory.CreateDirectory(folder);
                TextureDownload.SetOptedIn(folder,true);
                var initial=new System.Threading.Tasks.TaskCompletionSource<bool>();
                var texture=new System.Threading.Tasks.TaskCompletionSource<TextureRelease>();int calls=0;
                using(var check=new TextureUpdateCheck(folder,token=>{System.Threading.Interlocked.Increment(ref calls);return texture.Task;},(pack,token)=>System.Threading.Tasks.Task.FromResult(0L))) {
                    var startup=check.StartAfter(initial.Task);
                    Need(!startup.IsCompleted&&!check.IsChecking&&calls==0,"Cold HTTP checks overlapped");
                    initial.SetResult(false); // An offline game check still completes normally.
                    Need(startup.Wait(5000),"Startup waited for the background texture download");
                    Need(System.Threading.SpinWait.SpinUntil(()=>calls==1,5000)&&check.IsChecking,"Opted-in textures did not start after the game check");
                    Need(!texture.Task.IsCompleted,"Fixture stopped exercising background work");
                    var pending=check.CheckAsync();texture.SetResult(new TextureRelease{Version="1.2.3"});
                    Need(pending.Wait(5000)&&check.Status=="Textures up to date","Deferred texture check did not finish");
                }
                var closing=new System.Threading.Tasks.TaskCompletionSource<bool>();
                var closed=new TextureUpdateCheck(folder,token=>{calls++;return texture.Task;});
                var waiting=closed.StartAfter(closing.Task);closed.Dispose();closing.SetResult(true);
                Need(waiting.Wait(5000)&&calls==1,"Closing during the game check started texture work");
                TextureDownload.SetOptedIn(folder,false);
                using(var optedOut=new TextureUpdateCheck(folder,token=>{calls++;return texture.Task;})) {
                    optedOut.StartAfter(System.Threading.Tasks.Task.FromResult(true)).GetAwaiter().GetResult();
                    Need(calls==1&&!optedOut.IsChecking,"Sequenced startup changed texture opt-in");
                }
            });
            Test("texture checks are optional, coalesced and nonblocking",()=>{
                string folder=Path.Combine(root,"background-textures");Directory.CreateDirectory(folder);
                var release=new TextureRelease {Version="1.2.3"};
                var ready=new System.Threading.Tasks.TaskCompletionSource<TextureRelease>();int calls=0,scans=0;
                using(var check=new TextureUpdateCheck(folder,token=>{System.Threading.Interlocked.Increment(ref calls);return ready.Task;},(pack,token)=>{System.Threading.Interlocked.Increment(ref scans);return System.Threading.Tasks.Task.FromResult(1024L);})) {
                    check.StartIfOptedIn().GetAwaiter().GetResult();Need(calls==0&&!check.IsChecking,"Opted-out startup made a request");
                    TextureDownload.SetOptedIn(folder,true);var first=check.StartIfOptedIn();
                    Need(!first.IsCompleted&&check.IsChecking,"Background check blocked startup");
                    Need(Object.ReferenceEquals(first,check.CheckAsync()),"Concurrent checks were duplicated");
                    var page=new SettingsPage(new ResourceDictionary(),folder,true,check);bool busy=false;page.TextureBusyChanged+=value=>busy=value;
                    page.RefreshTextureCheck();Need(!busy&&((DockPanel)page.View.Children[0]).IsEnabled,"Background work blocked the settings editor");
                    Need(!Find<Button>(page.View,"CheckTexturePack").IsEnabled&&Find<TextBox>(page.View,"MouseSensitivity").IsEnabled,"Only texture actions should wait");
                    ready.SetResult(release);Need(first.Wait(5000),"Texture check did not finish");page.RefreshTextureCheck();
                    Need(calls==1&&scans==1&&check.DownloadBytes==1024&&check.Status.Contains("available"),"Cached texture result incorrect");
                    Need(Find<Button>(page.View,"DownloadTexturePack").IsEnabled,"Shared result did not reach settings");
                    check.StartIfOptedIn().GetAwaiter().GetResult();Need(calls==1,"Startup check repeated in the same session");
                    check.Installed(release);Need(check.Status=="Textures up to date"&&check.DownloadBytes==0,"Installation left stale update status");
                }
                using(var failed=new TextureUpdateCheck(folder,token=>{throw new IOException("Offline");})) {
                    failed.CheckAsync().GetAwaiter().GetResult();Need(!failed.IsChecking&&failed.HasChecked&&failed.Status.Contains("unavailable"),"Failure escaped background work");
                }
                var waiting=new System.Threading.Tasks.TaskCompletionSource<TextureRelease>();
                var cancelled=new TextureUpdateCheck(folder,token=>{token.Register(()=>waiting.TrySetCanceled());return waiting.Task;});
                var pending=cancelled.CheckAsync();cancelled.Dispose();Need(pending.Wait(5000)&&!cancelled.IsChecking,"Closing did not cancel background work");
            });
            Test("compact settings reflow and collapse without changing drafts",()=>{
                string folder=Path.Combine(root,"compact-settings");Directory.CreateDirectory(folder);
                var page=new SettingsPage(new ResourceDictionary(),folder,true);
                var save=Find<Button>(page.View,"SettingsSaveButton");Click(save);Need(!save.IsEnabled,"Initial save failed");
                var input=Find<Expander>(page.View,"SettingsInputmouseSection");
                var bindings=Find<Expander>(page.View,"SettingsKeybindingsSection");
                Need(input.IsExpanded&&!bindings.IsExpanded,"Compact card defaults changed");
                input.IsExpanded=false;input.IsExpanded=true;Need(!save.IsEnabled,"Presentation changed the saved draft");
                var sensitivity=Find<TextBox>(page.View,"MouseSensitivity");sensitivity.Text="0.2";
                var cards=Find<SettingsTiles>(page.View,"ControlsCards");
                cards.Measure(new Size(860,Double.PositiveInfinity));cards.Arrange(new Rect(0,0,860,cards.DesiredSize.Height));
                Need(cards.ColumnCount==2,"Wide settings did not use two columns");
                var localCard=(Border)Find<Expander>(page.View,"SettingsLocalmultiplayerSection").Parent;
                var bindingCard=(Border)bindings.Parent;
#if MACOS || LINUX
                Need(Math.Abs(bindingCard.Bounds.X-localCard.Bounds.X)<1&&bindingCard.Bounds.Y-localCard.Bounds.Bottom<=13,"Collapsed bindings left a gap below Local multiplayer: "+localCard.Bounds+" → "+bindingCard.Bounds);
#else
                var localSlot=System.Windows.Controls.Primitives.LayoutInformation.GetLayoutSlot(localCard);
                var bindingSlot=System.Windows.Controls.Primitives.LayoutInformation.GetLayoutSlot(bindingCard);
                Need(Math.Abs(bindingSlot.X-localSlot.X)<1&&bindingSlot.Y-localSlot.Bottom<=1,"Collapsed bindings left a gap below Local multiplayer");
#endif

                cards.Measure(new Size(620,Double.PositiveInfinity));cards.Arrange(new Rect(0,0,620,cards.DesiredSize.Height));
                Need(cards.ColumnCount==1,"Narrow settings did not stack");
                input.IsExpanded=false;input.IsExpanded=true;bindings.IsExpanded=true;
                Need(sensitivity.Text=="0.2"&&save.IsEnabled,"Collapse or resize lost the draft");
                Click(save);Need(!save.IsEnabled&&Math.Abs(GameSettings.Load(folder,null).Sensitivity-.2)<.0001,"Compact controls did not save");
            });
            Test("controller deadzones preserve legacy and tune each player",()=>{
                string folder=Path.Combine(root,"deadzone-settings");Directory.CreateDirectory(folder);
                var model=GameSettings.Load(folder,null);
                Need(model.ControllerDeadzone(0,false)==7849 && model.ControllerDeadzone(0,true)==7849,"Default deadzone changed");
                model.SetControllerDeadzone(1,true,1638);model.SetControllerDeadzone(2,false,0);model.Save();
                model=GameSettings.Load(folder,null);
                Need(model.ControllerDeadzone(1,true)==1638 && model.ControllerDeadzone(1,false)==7849 && model.ControllerDeadzone(2,false)==0,"Independent deadzones did not persist");
                var page=new SettingsPage(new ResourceDictionary(),folder,true);
                var aim=Find<Slider>(page.View,"Player2AimDeadzone");var save=Find<Button>(page.View,"SettingsSaveButton");
                for(int player=1;player<=4;player++)
                    Need(Find<Expander>(page.View,"Player"+player+"DeadzoneSection").IsExpanded==(player==1),"Wrong default expanded deadzone player");
                bool dirty=save.IsEnabled;
                var firstPlayer=Find<Expander>(page.View,"Player1DeadzoneSection");
                var secondPlayer=Find<Expander>(page.View,"Player2DeadzoneSection");
                firstPlayer.IsExpanded=false;secondPlayer.IsExpanded=true;
                Need(save.IsEnabled==dirty,"Expanding or collapsing a player changed the settings draft");
                Need(aim.Value==5,"Aim percentage incorrect");
                Need(aim.Minimum==0 && aim.Maximum==100 && aim.TickFrequency==1 && aim.IsSnapToTickEnabled,"Deadzone slider bounds/steps changed");
                Need(Find<TextBlock>(page.View,"Player2AimDeadzoneValue").Text=="5%","Initial percentage missing");
                aim.Value=8;Need(Find<TextBlock>(page.View,"Player2AimDeadzoneValue").Text=="8%","Live percentage missing");Need(save.IsEnabled,"Deadzone edit not dirty");
                secondPlayer.IsExpanded=false;secondPlayer.IsExpanded=true;
                Need(aim.Value==8,"Collapsing a player lost a draft deadzone");Click(save);
                model=GameSettings.Load(folder,null);Need(model.ControllerDeadzone(1,true)==2621 && model.ControllerDeadzone(1,false)==7849,"UI deadzone save failed");
                model.Sensitivity=.15;model.Save();model=GameSettings.Load(folder,null);
                Need(model.ControllerDeadzone(1,true)==2621 && model.ControllerDeadzone(2,false)==0,"Unrelated save lost deadzones");
            });
            Test("settings drafts, FOV reset, cancel and save",()=>{
                var page=new SettingsPage(new ResourceDictionary(),root,true);page.SelectTab(1);
                var fov=Find<Slider>(page.View,"VerticalFovSlider");var number=Find<TextBlock>(page.View,"VerticalFovValue");
                fov.Value=80;Need(number.Text=="80°","FOV label did not follow slider");
                bool cancelled=false;page.Cancelled+=()=>cancelled=true;Click(Find<Button>(page.View,"SettingsCancelButton"));
                Need(cancelled&&!Directory.Exists(Path.Combine(root,"Settings")),"Cancel saved a draft");
                Click(Find<Button>(page.View,"ResetFovButton"));Need(fov.Value==55,"FOV reset differs");
                fov.Value=75;Click(Find<Button>(page.View,"SettingsSaveButton"));Need(GameSettings.Load(root,null).VerticalFov==75,"Shared page did not save FOV");
            });
            Test("communications exposes both chat bindings and saves edits",()=>{
                string folder=Path.Combine(root,"communications-settings");Directory.CreateDirectory(folder);
                var page=new SettingsPage(new ResourceDictionary(),folder,true);
                var section=Find<Expander>(page.View,"SettingsCommunicationsSection");
                Need(section.IsExpanded,"Chat bindings should be immediately visible");
                var all=Find<Button>(section,"Binding_chat_all_0");var team=Find<Button>(section,"Binding_chat_team_0");
                Find<Button>(section,"Binding_chat_all_1");Find<Button>(section,"Binding_chat_team_1");
                var general=Find<Expander>(page.View,"SettingsKeybindingsSection");
                Need(!All(general).OfType<Button>().Any(b=>(b.Name??"").StartsWith("Binding_chat_")),"Chat bindings appear twice");
                Func<string,Button> action=label=>All(page.View).OfType<Button>().Single(b=>b.Name!="SettingsCancelButton"&&Convert.ToString(b.Content)==label);
                Click(all);Need(Find<Border>(page.View,"BindingCaptureArea")!=null,"All Chat has no capture prompt");Click(action("Clear binding"));
                Click(team);Click(action("Bind Escape"));Click(action("Move binding"));
                Click(Find<Button>(page.View,"SettingsSaveButton"));
                var saved=GameSettings.Load(folder,null);
                Need(GameSettings.KeyCode(saved.Binding(Array.IndexOf(GameSettings.Actions,"chat_all"))[0])==0,"All Chat clear was not saved");
                Need(GameSettings.KeyCode(saved.Binding(Array.IndexOf(GameSettings.Actions,"chat_team"))[0])==27,"Team Chat rebind was not saved");
                page=new SettingsPage(new ResourceDictionary(),folder,true);
                Need(Convert.ToString(Find<Button>(page.View,"Binding_chat_all_0").Content)=="Unbound" && Convert.ToString(Find<Button>(page.View,"Binding_chat_team_0").Content)=="Escape","Chat edits did not reload");
            });
            Test("chat appearance saves, reloads and restores without changing bindings",()=>{
                string folder=Path.Combine(root,"chat-appearance");Directory.CreateDirectory(folder);
                var initial=GameSettings.Load(folder,null);initial.ChatTextSize=137;initial.Save();
                var page=new SettingsPage(new ResourceDictionary(),folder,true);
                Func<string,ComboBox> choice=name=>Find<ComboBox>(page.View,name);
                var size=Find<Slider>(page.View,"ChatTextSize");var opacity=Find<Slider>(page.View,"ChatBackgroundOpacity");var duration=choice("ChatMessageDuration");
                Need(size.Value==137,"Custom text size was lost");
                Need(size.Minimum==75 && size.Maximum==150 && opacity.Minimum==0 && opacity.Maximum==255,"Slider limits changed");
                size.Value=150;
                opacity.Value=0;
                duration.SelectedItem=duration.Items.Cast<ComboBoxItem>().Single(i=>(int)i.Tag==30);
                Need(Find<Button>(page.View,"SettingsSaveButton").IsEnabled,"Appearance did not mark draft dirty");
                Click(Find<Button>(page.View,"SettingsSaveButton"));var saved=GameSettings.Load(folder,null);
                Need(saved.ChatTextSize==150 && saved.ChatBackgroundOpacity==0 && saved.ChatMessageDuration==30,"Appearance did not persist");
                Need(saved.Binding(Array.IndexOf(GameSettings.Actions,"chat_all")).SequenceEqual(initial.Binding(Array.IndexOf(GameSettings.Actions,"chat_all"))),"Appearance changed bindings");
                page=new SettingsPage(new ResourceDictionary(),folder,true);Click(Find<Button>(page.View,"ResetChatAppearance"));
                Click(Find<Button>(page.View,"SettingsSaveButton"));saved=GameSettings.Load(folder,null);
                Need(saved.ChatTextSize==100 && saved.ChatBackgroundOpacity==185 && saved.ChatMessageDuration==10,"Restore did not keep original appearance");
            });
            Test("binding capture, conflict cancel, reassignment and clear",()=>{
                var page=new SettingsPage(new ResourceDictionary(),root,true);

                var binding=All(page.View).OfType<Button>().First(b=>Tip(b)==GameSettings.Labels[0]+", binding 1");
                Func<string,Button> action=label=>All(page.View).OfType<Button>().Single(b=>b.Name!="SettingsCancelButton"&&Convert.ToString(b.Content)==label);
                string original=Convert.ToString(binding.Content);Click(binding);Need(Find<Border>(page.View,"BindingCaptureArea")!=null,"No capture prompt");
                Click(action("Bind Escape"));Click(action("Cancel"));Need(Convert.ToString(binding.Content)==original,"Cancelled conflict changed binding");
                Click(binding);Click(action("Bind Escape"));Click(action("Move binding"));Need(Convert.ToString(binding.Content)=="Escape","Conflict move failed");
                Click(Find<Button>(page.View,"SettingsSaveButton"));var saved=GameSettings.Load(root,null);
                Need(GameSettings.KeyCode(saved.Binding(0)[0])==27&&saved.Binding(6).All(t=>GameSettings.KeyCode(t)!=27),"Conflict was not removed from previous action");
                Click(binding);Click(action("Clear binding"));Need(Convert.ToString(binding.Content)=="Unbound","Clear did not update draft");
            });
            Test("Discord uses the same settings model and preserves other settings",()=>{
                var page=new SettingsPage(new ResourceDictionary(),root,true);page.SelectTab(2);
                Find<CheckBox>(page.View,"DiscordPresenceEnabled").IsChecked=true;Find<TextBox>(page.View,"DiscordApplicationId").Text="123456789012345678";
                Click(Find<Button>(page.View,"SettingsSaveButton"));var saved=GameSettings.Load(root,null);
                Need(saved.DiscordEnabled&&saved.DiscordApplicationId=="123456789012345678"&&saved.VerticalFov==75,"Discord save changed other settings");
            });
            Test("both launchers migrate retired timing preferences",()=>{
                string shared=Path.Combine(root,"high-refresh");Directory.CreateDirectory(Path.Combine(shared,"Settings"));
                File.WriteAllText(Path.Combine(shared,"Settings/runtime.conf"),"frame_interp = 2\nframe_target = 144\nrefresh_rate = 120\nframe_cap = 0\n");
                var page=new SettingsPage(new ResourceDictionary(),shared,true);page.SelectTab(1);
                Find<Slider>(page.View,"VerticalFovSlider").Value=70;
                Click(Find<Button>(page.View,"SettingsSaveButton"));var saved=GameSettings.Load(shared,null);
                Need(saved.VerticalFov==70 && saved.PresentationFps==0 && saved.RefreshRate==0 && saved.Interpolation==1 && saved.FrameCap=="60","Retired timing settings survived migration");
            });
            Test("Developer Tools opt-in saves with an inline warning and configured shortcut",()=>{
                string folder=Path.Combine(root,"developer-tools");Directory.CreateDirectory(folder);
                var model=GameSettings.Load(folder,null);model.Assign(34,0,114,true);model.Save();
                var page=new SettingsPage(new ResourceDictionary(),folder,true);page.SelectTab(3);
                var toggle=Find<CheckBox>(page.View,"DeveloperToolsEnabled");
                var save=Find<Button>(page.View,"SettingsSaveButton");
                Click(save);Need(toggle.IsChecked==false && !save.IsEnabled,"Tools must default OFF with a clean saved draft");
                var warning=Find<TextBlock>(page.View,"DeveloperToolsWarning");
                var section=All(page.View).OfType<StackPanel>().Single(p=>p.Children.Contains(toggle));
                Need(section.Children.Contains(warning)&&warning.Text.Contains("Use with caution."),"Warning must be inline beside the setting before opt-in");
                Need(Find<TextBlock>(page.View,"DeveloperToolsShortcut").Text.Contains("Press F3 to open"),"Inline shortcut ignores configured binding");
                toggle.IsChecked=true;
                Need(!All(page.View).OfType<Button>().Any(b=>String.Equals(b.Content,"Continue")),"Developer Tools still opens a warning prompt");
                Need(toggle.IsEnabled&&save.IsEnabled,"Inline opt-in must leave settings available and enable Save");Click(save);
                Need(GameSettings.Load(folder,null).DeveloperToolsEnabled && !save.IsEnabled,"Tools ON not saved");
                toggle.IsChecked=false;Need(save.IsEnabled,"Tools OFF did not enable Save");Click(save);
                var saved=GameSettings.Load(folder,null);
                Need(!saved.DeveloperToolsEnabled && GameSettings.KeyCode(saved.Binding(34)[0])==114,"Tools OFF lost shortcut");
            });
            Test("beta audio opt-in, draft state and game-menu synchronization",()=>{
                string folder=Path.Combine(root,"enhanced-audio");Directory.CreateDirectory(folder);
                string sidecar=Path.Combine(folder,"Settings/pc-audio.ini");
                var page=new SettingsPage(new ResourceDictionary(),folder,true);page.SelectTab(3);
                var toggle=Find<CheckBox>(page.View,"EnhancedAudio");
                Need(toggle.IsChecked==false,"Enhanced Audio must default OFF");
                Need(Convert.ToString(toggle.Content).Contains("Beta"),"Audio toggle lacks beta label");
                Need(Find<TextBlock>(page.View,"EnhancedAudioBetaNote").Text.Contains("game build"),"Compatibility hint missing");
                toggle.IsChecked=true;Click(Find<Button>(page.View,"SettingsSaveButton"));
                Need(File.ReadAllText(sidecar)=="TSFP_AUDIO_V1 1\n" && GameSettings.Load(folder,null).EnhancedAudio,"Launcher/game formats differ");
                var save=Find<Button>(page.View,"SettingsSaveButton");Need(!save.IsEnabled,"Saved audio draft remains dirty");
                toggle.IsChecked=false;Need(save.IsEnabled,"Audio edit did not enable Save");Click(save);
                Need(File.ReadAllText(sidecar)=="TSFP_AUDIO_V1 0\n","Audio OFF did not save");
                File.WriteAllText(sidecar,"TSFP_AUDIO_V1 1\n"); // Simulate the in-game menu.
                var reopened=new SettingsPage(new ResourceDictionary(),folder,true);reopened.SelectTab(3);
                Need(Find<CheckBox>(reopened.View,"EnhancedAudio").IsChecked==true,"In-game audio choice not reflected");
                var model=GameSettings.Load(folder,null);model.Sensitivity=.2;model.Save();
                Need(GameSettings.Load(folder,null).EnhancedAudio,"Unrelated save reset the audio choice");
            });
            Test("individual audio controls retain their choices across the master switch",()=>{
                string folder=Path.Combine(root,"audio-features");Directory.CreateDirectory(folder);
                string sidecar=Path.Combine(folder,"Settings/pc-audio.ini");
                var page=new SettingsPage(new ResourceDictionary(),folder,true);page.SelectTab(3);
                var master=Find<CheckBox>(page.View,"EnhancedAudio");
                var range=Find<CheckBox>(page.View,"ExtendedGunfire");
                var environment=Find<CheckBox>(page.View,"EnvironmentalAudio");
                Need(!range.IsEnabled && range.IsChecked==true,"Default child preference was lost while OFF");
                master.IsChecked=true;range.IsChecked=false;environment.IsChecked=false;
                Click(Find<Button>(page.View,"SettingsSaveButton"));
                Need(File.ReadAllText(sidecar)=="TSFP_AUDIO_V2 1 1 0 0 1\n","Custom audio format differs from game");
                master.IsChecked=false;Click(Find<Button>(page.View,"SettingsSaveButton"));
                Need(File.ReadAllText(sidecar)=="TSFP_AUDIO_V2 0 1 0 0 1\n" && !range.IsEnabled,"Master OFF reset children");
                var model=GameSettings.Load(folder,null);model.Sensitivity=.2;model.Save();
                Need(!model.ExtendedGunfire && !model.EnvironmentalAudio && model.SpatialAudio && model.AmbientAudio,"Unrelated save lost custom choices");
                File.WriteAllText(sidecar,"TSFP_AUDIO_V2 1 0 1 1 0\n");
                var reopened=new SettingsPage(new ResourceDictionary(),folder,true);reopened.SelectTab(3);
                Need(Find<CheckBox>(reopened.View,"SpatialAudio").IsChecked==false && Find<CheckBox>(reopened.View,"AmbientAudio").IsChecked==false,"Game-side custom settings were not loaded");
            });
            Test("beta audio invalid and concurrent preferences are preserved",()=>{
                string folder=Path.Combine(root,"enhanced-audio-conflict");Directory.CreateDirectory(folder);
                var model=GameSettings.Load(folder,null);model.Save();
                string sidecar=Path.Combine(folder,"Settings/pc-audio.ini");
                File.WriteAllText(sidecar,"TSFP_AUDIO_V1 1\n");
                bool rejected=false;try{model.Save();}catch{rejected=true;}
                Need(rejected && File.ReadAllText(sidecar)=="TSFP_AUDIO_V1 1\n","Concurrent in-game change was overwritten");
                foreach(string invalid in new[]{"TSFP_AUDIO_V1 2","TSFP_AUDIO_V2 1","TSFP_AUDIO_V1 1 extra", "TSFP_AUDIO_V2 1 0 1 0 2","TSFP_AUDIO_V2 1 0 1 0 1 extra"}) {
                    File.WriteAllText(sidecar,invalid);rejected=false;try{GameSettings.Load(folder,null);}catch{rejected=true;}
                    Need(rejected && File.ReadAllText(sidecar)==invalid,"Invalid audio preference was accepted or rewritten");
                }
            });
            Test("beta audio failure rolls back the settings transaction",()=>{
                string folder=Path.Combine(root,"enhanced-audio-rollback");Directory.CreateDirectory(folder);
                var model=GameSettings.Load(folder,null);model.Save();
                var files=LauncherPlatform.Settings(folder).Select(p=>Core.PathIn(folder,p)).ToArray();
                var before=files.Select(File.ReadAllBytes).ToArray();
                Directory.CreateDirectory(files[5]+".bak");model.EnhancedAudio=true;model.VerticalFov=75;
                bool rejected=false;try{model.Save();}catch{rejected=true;}
                Need(rejected,"Blocked audio backup should reject Save");
                for(int i=0;i<files.Length;i++)Need(File.ReadAllBytes(files[i]).SequenceEqual(before[i]),"Partial settings commit survived audio failure");
            });
            Test("audio volume sliders, category round trips and unchanged enhancement preference",()=>{
                string folder=Path.Combine(root,"audio-mix");Directory.CreateDirectory(folder);
                var page=new SettingsPage(new ResourceDictionary(),folder,true);page.SelectTab(3);
                var save=Find<Button>(page.View,"SettingsSaveButton");
                for(int i=0;i<6;i++) {
                    var slider=Find<Slider>(page.View,"Audio"+GameSettings.AudioVolumeLabels[i]+"Volume");
                    Need(slider.Value==100 && slider.IsEnabled,"Volume must default to 100 and work with enhancement OFF");
                    slider.Value=i*17;Need(save.IsEnabled,"Volume edit was not tracked");
                }
                Click(save);Need(!save.IsEnabled,"Saved volume draft is dirty");
                var model=GameSettings.Load(folder,null);
                Need(!model.EnhancedAudio,"Volumes enabled the enhancement master");
                Need(model.AudioVolumes.SequenceEqual(new[]{0,17,34,51,68,85}),"Volume order/values lost");
                string file=Core.PathIn(folder,LauncherPlatform.Settings(folder)[7]);
                Need(File.ReadAllText(file)=="TSFP_AUDIO_MIX_V1 0 17 34 51 68 85\n","Game/launcher mix format mismatch");
                model.Sensitivity=.2;model.Save();
                Need(GameSettings.Load(folder,null).AudioVolumes.SequenceEqual(new[]{0,17,34,51,68,85}),"Unrelated save reset volume");
                model.AudioVolumes[0]=101;bool rejected=false;try{model.Save();}catch{rejected=true;}
                Need(rejected,"Out-of-range gain was saved");
                model=GameSettings.Load(folder,null);File.WriteAllText(file,"TSFP_AUDIO_MIX_V1 100 100 100 100 100 100\n");
                rejected=false;try{model.Save();}catch{rejected=true;}Need(rejected,"External mix edit was overwritten");
                foreach(string invalid in new[]{"", "TSFP_AUDIO_MIX_V2 1 1 1 1 1 1", "TSFP_AUDIO_MIX_V1 01 1 1 1 1 1",
                    "TSFP_AUDIO_MIX_V1 101 1 1 1 1 1", "TSFP_AUDIO_MIX_V1 1 1 1 1 1 1 extra",
                    "TSFP_AUDIO_MIX_V1 1 1 1 1 1", "TSFP_AUDIO_MIX_V1 1 1 1 1 1 1\0", "\ufeffTSFP_AUDIO_MIX_V1 1 1 1 1 1 1"}) {
                    File.WriteAllText(file,invalid);rejected=false;try{GameSettings.Load(folder,null);}catch{rejected=true;}
                    Need(rejected && File.ReadAllBytes(file).SequenceEqual(System.Text.Encoding.UTF8.GetBytes(invalid)),"Malformed mix settings were changed or accepted: "+invalid);
                }
            });
            Test("dialogue focus and impact range migrate, retain volumes and remain optional",()=>{
                string folder=Path.Combine(root,"audio-listening");Directory.CreateDirectory(folder);
                var page=new SettingsPage(new ResourceDictionary(),folder,true);page.SelectTab(3);
                var focus=Find<CheckBox>(page.View,"DialogueFocus");var range=Find<ComboBox>(page.View,"ImpactRange");
                var save=Find<Button>(page.View,"SettingsSaveButton");
                Need(focus.IsChecked==false && range.SelectedIndex==0,"Listening changes must be opt-in");
                for(int duck=0;duck<=1;duck++)for(int mode=0;mode<=2;mode++) {
                    focus.IsChecked=duck!=0;range.SelectedIndex=mode;
                    if(save.IsEnabled)Click(save);
                    var model=GameSettings.Load(folder,null);
                    Need(model.DialogueFocus==(duck!=0) && model.ImpactRange==mode,"Listening choices not saved");
                    Need(model.AudioVolumes.All(v=>v==100) && !model.EnhancedAudio,"Listening changed gain or enhancements");
                }
                var retained=GameSettings.Load(folder,null);retained.Sensitivity=.2;retained.Save();
                Need(GameSettings.Load(folder,null).DialogueFocus && GameSettings.Load(folder,null).ImpactRange==2,"Unrelated save lost listening choices");
                string file=Core.PathIn(folder,LauncherPlatform.Settings(folder)[7]);
                Need(File.ReadAllText(file)=="TSFP_AUDIO_MIX_V2 100 100 100 100 100 100 1 2\n","Native/launcher listening formats differ");
                retained.DialogueFocus=false;retained.ImpactRange=0;retained.Save();
                Need(File.ReadAllText(file)=="TSFP_AUDIO_MIX_V1 100 100 100 100 100 100\n","Original choices did not retain V1 compatibility");
                foreach(string invalid in new[]{"TSFP_AUDIO_MIX_V2 100 100 100 100 100 100 2 0","TSFP_AUDIO_MIX_V2 100 100 100 100 100 100 1 3",
                    "TSFP_AUDIO_MIX_V2 100 100 100 100 100 100 01 0", "TSFP_AUDIO_MIX_V2 100 100 100 100 100 100 1 2 extra"}) {
                    File.WriteAllText(file,invalid);bool rejected=false;try{GameSettings.Load(folder,null);}catch{rejected=true;}
                    Need(rejected && File.ReadAllText(file)==invalid,"Malformed listening settings accepted or changed");
                }
            });
            Test("late audio mix failure restores every earlier settings file",()=>{
                string folder=Path.Combine(root,"audio-mix-rollback");Directory.CreateDirectory(folder);
                var model=GameSettings.Load(folder,null);model.Save();
                var files=LauncherPlatform.Settings(folder).Select(p=>Core.PathIn(folder,p)).ToArray();
                var before=files.Select(File.ReadAllBytes).ToArray();
                Directory.CreateDirectory(files[7]+".bak");model.AudioVolumes[3]=40;model.VerticalFov=75;
                bool rejected=false;try{model.Save();}catch{rejected=true;}Need(rejected,"Mix backup failure was ignored");
                for(int i=0;i<files.Length;i++)Need(File.ReadAllBytes(files[i]).SequenceEqual(before[i]),"Mix failure left a partial save");
            });
            Test("native frame-rate defaults, beta selection and game-menu synchronization",()=>{
                string folder=Path.Combine(root,"native-fps");Directory.CreateDirectory(Path.Combine(folder,"Settings"));
                string sidecar=Path.Combine(folder,"Settings/pc-frame-rate.ini");
                File.WriteAllText(Path.Combine(folder,"Settings/runtime.conf"),"native_fps = 144\nfuture_setting = retained\n");
                var page=new SettingsPage(new ResourceDictionary(),folder,true);page.SelectTab(1);
                var picker=Find<ComboBox>(page.View,"NativeFrameRate");
                Need(picker.Items.Count==4 && picker.SelectedIndex==0,"High refresh must remain opt-in");
                Need(Find<TextBlock>(page.View,"NativeFrameRateBetaNote").Text.Contains("Arcade"),"Missing beta limitations");
                picker.SelectedIndex=2;Click(Find<Button>(page.View,"SettingsCancelButton"));
                Need(!File.Exists(sidecar),"Cancelled draft changed the game preference");
                foreach(int choice in new[]{3,2,1,0}) {
                    picker.SelectedIndex=choice;Click(Find<Button>(page.View,"SettingsSaveButton"));
                    int rate=GameSettings.NativeFrameRates[choice];
                    Need(GameSettings.Load(folder,null).NativeFps==rate,"Saved rate did not round trip");
                    Need(File.ReadAllText(sidecar)=="TSFP_FRAME_RATE_V1 "+rate+"\n","Game-menu sidecar format differs");
                    var info=GameSettings.StartInfo(folder);
                    Need(info.EnvironmentVariables["TSFP_NATIVE_FPS"]==rate.ToString(),"Launch did not select the saved timing mode");
                    Need(info.EnvironmentVariables["RECOMP_FRAME_INTERP"]=="1" && info.EnvironmentVariables["RECOMP_FRAME_TARGET"]=="0" && info.EnvironmentVariables["RECOMP_FPS_CAP"]=="60","Retired presentation settings were reactivated");
                }
                Need(File.ReadAllText(Path.Combine(folder,"Settings/runtime.conf")).Contains("future_setting = retained"),"Unrelated setting lost");
                File.WriteAllText(sidecar,"TSFP_FRAME_RATE_V1 120\n"); // Simulate in-game settings.
                var reopened=new SettingsPage(new ResourceDictionary(),folder,true);reopened.SelectTab(1);
                Need(Find<ComboBox>(reopened.View,"NativeFrameRate").SelectedIndex==1,"In-game choice not reflected");
                Find<Slider>(reopened.View,"VerticalFovSlider").Value=70;Click(Find<Button>(reopened.View,"SettingsSaveButton"));
                Need(GameSettings.Load(folder,null).NativeFps==120,"Unrelated edit reset frame rate");
            });
            Test("native frame-rate rejects invalid or concurrently changed preferences",()=>{
                string folder=Path.Combine(root,"native-fps-conflict");Directory.CreateDirectory(folder);
                var model=GameSettings.Load(folder,null);model.Save();
                string sidecar=Path.Combine(folder,"Settings/pc-frame-rate.ini");
                File.WriteAllText(sidecar,"TSFP_FRAME_RATE_V1 144\n");
                Need(GameSettings.Load(folder,null).NativeFps==120,"Legacy 144 preference did not migrate to 120");
                bool rejected=false;try{model.NativeFps=120;model.Save();}catch{rejected=true;}
                Need(rejected && File.ReadAllText(sidecar)=="TSFP_FRAME_RATE_V1 144\n","Concurrent game preference was overwritten");
                foreach(string invalid in new[]{"TSFP_FRAME_RATE_V1 60","TSFP_FRAME_RATE_V1 300","TSFP_FRAME_RATE_V2 144","TSFP_FRAME_RATE_V1 144 extra"}) {
                    File.WriteAllText(sidecar,invalid);rejected=false;try{GameSettings.Load(folder,null);}catch{rejected=true;}
                    Need(rejected && File.ReadAllText(sidecar)==invalid,"Invalid sidecar was accepted or rewritten");
                }
            });
            Test("native frame-rate failure rolls back all earlier settings writes",()=>{
                string folder=Path.Combine(root,"native-fps-rollback");Directory.CreateDirectory(folder);
                var model=GameSettings.Load(folder,null);model.Save();
                var files=LauncherPlatform.Settings(folder).Select(p=>Core.PathIn(folder,p)).ToArray();
                var before=files.Select(File.ReadAllBytes).ToArray();
                Directory.CreateDirectory(files[4]+".bak");model.NativeFps=240;model.VerticalFov=75;
                bool rejected=false;try{model.Save();}catch{rejected=true;}
                Need(rejected,"Blocked backup should reject save");
                for(int i=0;i<files.Length;i++)Need(File.ReadAllBytes(files[i]).SequenceEqual(before[i]),"Partial settings commit survived");
            });
            Test("news selection, stale notes and toolbar spacing",()=>{
                var page=new WhatsNewPage();page.SetVersions("v1.0.0","1.0.0",false);
                var game=new Release{Tag="v1.1.0",Url=ReleaseClient.ReleasesPage,Notes="## Changes\n- **Shared** release"};
                var launcher=new Release{Tag="1.1.0",Url=ReleaseClient.ReleasesPage+"/tag/launcher-v1.1.0"};
                page.SetNews(new ReleaseNews{Game=game,Launcher=launcher,CheckedUtc=DateTime.UtcNow});
                Need(page.SelectedUrl==game.Url&&page.OnGitHub.IsEnabled,"Game release selection failed");Click(page.LauncherTab);
                Need(page.SelectedUrl==launcher.Url,"Launcher tab did not switch notes");page.SetLoading(true);Need(!page.Refresh.IsEnabled,"Refresh was not locked");page.Failed();
                Need(page.Refresh.IsEnabled&&page.SelectedUrl==launcher.Url&&page.StatusText.Contains("Showing notes checked"),"Failed refresh lost previous notes");
                Need(page.GameTab.Margin.Right>=10&&page.LauncherTab.Margin.Right>=10&&page.Refresh.Margin.Right>=10,"Shared toolbar spacing regressed");
            });
            Test("installed-only notes remain selectable and issue errors retain their age",()=>{
                var page=new WhatsNewPage();page.SetVersions("v1.0.0","1.0.0",false);
                page.SetNews(new ReleaseNews{InstalledGame=new Release{Tag="v1.0.0",Url=ReleaseClient.ReleasesPage},CheckedUtc=DateTime.UtcNow});
                Need(page.Edition.SelectedIndex==1&&page.SelectedUrl!=null,"Installed-only notes were lost");
                page.SetIssues(new KnownIssues{Items=new[]{new KnownIssue{Number=12,Title="Literal <Button>"}},CheckedUtc=DateTime.UtcNow});page.IssuesFailed();
                Need(page.RefreshIssues.IsEnabled&&page.IssuesStatusText.Contains("Showing the list checked"),"Issue refresh failure lost stale status");
            });
            Test("version selection persists across pagination and locks while busy",()=>{
                var page=new GameVersionsPage();page.SetInstalled("v1.0.0");
                page.SetReleases(new GameReleaseList{Releases=new[]{new Release{Tag="v1.0.0",Url=ReleaseClient.ReleasesPage}},HasMore=true},true);
                page.SetReleases(new GameReleaseList{Releases=new[]{new Release{Tag="v1.1.0",Url=ReleaseClient.ReleasesPage}}},false);
                Need(page.Count==2&&page.Selected.Tag=="v1.0.0"&&page.Install.Content.ToString().StartsWith("Reinstall"),"Pagination changed selected version");
                page.SetBusy(true,false);Need(!page.Install.IsEnabled&&!page.Refresh.IsEnabled,"Busy version page accepted changes");page.SetBusy(false,true);Need(!page.Install.IsEnabled,"Running game could be replaced");
                page.SetBusy(false,false);page.SetLoading(true);page.Failed();Need(page.Count==2&&page.Install.IsEnabled,"Failure discarded loaded releases");
            });
            Test("maintenance locks navigation while retaining cancellation",()=>{
                var repair=new MaintenancePage(false,true);var diagnostics=new MaintenancePage(true,true);var area=new MaintenanceArea(repair,diagnostics);
                repair.SetBusy(true,false);area.SetBusy(true);area.Tabs.SelectedIndex=1;
                Need(area.Tabs.SelectedIndex==0&&!repair.VerifyGame.IsEnabled&&repair.Cancel.IsEnabled,"Maintenance did not keep cancel available and lock navigation");
                area.SetBusy(false);area.Tabs.SelectedIndex=1;Need(area.Tabs.SelectedIndex==1,"Maintenance stayed locked");
                repair.SetVerification(new VerificationResult{Version="v1.0.0"},new VerificationResult{Version=LauncherVersion.Value});repair.SetBusy(false,false);
                Need(repair.RepairGame.IsEnabled&&repair.RepairLauncher.IsEnabled,"Verified files cannot be repaired");repair.SetBusy(false,true);Need(!repair.RepairGame.IsEnabled&&!repair.RepairLauncher.IsEnabled,"Repair allowed during play");
            });
            Test("capture health distinguishes current, stale, missing and blocked capture",()=>{
                string folder=Path.Combine(root,"capture-health");Directory.CreateDirectory(folder);
                Need(CrashReports.CaptureHealth(folder).Contains("Game not installed"),"Missing game claimed support");
                string game=Core.PathIn(folder,LauncherPlatform.GamePath(folder));Directory.CreateDirectory(Path.GetDirectoryName(game));File.WriteAllText(game,"fixture");
#if !MACOS && !LINUX
                Need(CrashReports.CaptureHealth(folder).Contains("helper missing"),"Missing helper claimed support");
                File.WriteAllText(Path.Combine(Path.GetDirectoryName(game),"tsfp_crash_helper.exe"),"fixture");
#endif
                Need(CrashReports.CaptureHealth(folder).Contains("no tracked game"),"Idle helper presence claimed live health");
                string id=GameSessions.Begin(folder,"20261024-120000-000");
                using(var process=System.Diagnostics.Process.GetCurrentProcess()) {
                    GameSessions.Started(folder,id,process);
                    Need(CrashReports.CaptureHealth(folder).Contains("has not confirmed"),"Old game claimed a handshake");
                    string path=Core.PathIn(folder,"Logs/Crashes/capture-health.json");
                    Action<string,int,bool> record=(session,pid,armed)=>File.WriteAllText(path,Json.Encode(new {schema=1,session_id=session,pid=process.Id,helper_pid=pid,armed=armed}));
                    record(id,process.Id,true);Need(CrashReports.CaptureHealth(folder).Contains("Helper responding"),"Valid current heartbeat rejected");
                    Need(InstallationMaintenance.Report(folder,null,null,"fixture").Contains("Freeze monitoring armed"),"Diagnostics omitted health");
                    record(id,process.Id,false);Need(CrashReports.CaptureHealth(folder).Contains("Waiting for guest"),"Unarmed capture called armed");
                    record(new string('e',32),process.Id,true);Need(CrashReports.CaptureHealth(folder).Contains("no matching"),"Old session heartbeat accepted");
                    record(id,process.Id,true);File.SetLastWriteTimeUtc(path,DateTime.UtcNow.AddSeconds(-30));Need(CrashReports.CaptureHealth(folder).Contains("stale"),"Stale helper accepted");
                    record(id,process.Id,true);File.SetLastWriteTimeUtc(path,DateTime.UtcNow.AddMinutes(2));Need(CrashReports.CaptureHealth(folder).Contains("stale"),"Future-dated helper accepted");
                    record(id,Int32.MaxValue,true);Need(CrashReports.CaptureHealth(folder).Contains("Degraded"),"Dead helper accepted");
                    record(id,process.Id,true);
                    string marker=Core.PathIn(folder,".launcher/game-session.json");var current=Json.Object(File.ReadAllText(marker));
                    current["game_started_ticks"]=(process.StartTime.ToUniversalTime().Ticks+1).ToString();File.WriteAllText(marker,Json.Encode(current));
                    Need(!CrashReports.CaptureHealth(folder).Contains("Helper responding"),"Reused game PID accepted");
                    current["game_started_ticks"]=process.StartTime.ToUniversalTime().Ticks.ToString();File.WriteAllText(marker,Json.Encode(current));
                    File.WriteAllText(path,"private path and malformed JSON");Need(!CrashReports.CaptureHealth(folder).Contains("private path"),"Health leaked raw metadata");
                    File.WriteAllText(path,new string('x',2049));Need(CrashReports.CaptureHealth(folder).Contains("invalid"),"Oversized record accepted");
                    File.Delete(path);Directory.Delete(Path.GetDirectoryName(path));File.WriteAllText(Path.GetDirectoryName(path),"blocked storage");
                    Need(CrashReports.CaptureHealth(folder).Contains("storage unavailable"),"Blocked storage claimed writable");
                }
            });
            Test("breadcrumb exports are bounded and preserve unknown files",()=>{
                string folder=Path.Combine(root,"breadcrumb-export");Directory.CreateDirectory(folder);
                string name="crash-20261024-120000000-0000000001-123456";
                string report=CrashReports.Folder(folder,name);Directory.CreateDirectory(report);
                File.WriteAllText(Path.Combine(report,"capture.lock"),"");
                foreach(string platform in new[]{"macos-arm64","linux-x64","linux-arm64"}) {
                    File.WriteAllText(Path.Combine(report,"report.json"),Json.Encode(new{schema=1,kind="unhandled_exception",platform=platform,signal=11,native_capture_saved=true,executable_sha256=new string('a',64)}));
                    string summary=CrashReports.Summary(folder);
                    Need(summary.Contains("Fatal native signal 11") && summary.Contains("Native context: saved"),"Native crash platform was not recognized: "+platform);
                }
                File.WriteAllText(Path.Combine(report,"report.json"),"{\"schema\":1,\"kind\":\"suspected_hang\"}");
                File.WriteAllText(Path.Combine(report,"breadcrumbs.txt"),"1 0 scene-id 4\n");
                File.WriteAllText(Path.Combine(report,"private-file"),"private");
                string zip=Path.Combine(folder,"export.zip");CrashReports.Export(folder,name,zip);
                using(var archive=System.IO.Compression.ZipFile.OpenRead(zip))Need(archive.GetEntry("breadcrumbs.txt")!=null && archive.GetEntry("private-file")==null,"Wrong breadcrumb export contents");
                File.WriteAllText(Path.Combine(report,"breadcrumbs.txt"),new string('x',8193));bool rejected=false;
                try{CrashReports.Export(folder,name,Path.Combine(folder,"large.zip"));}catch(System.IO.InvalidDataException){rejected=true;}
                Need(rejected && !File.Exists(Path.Combine(folder,"large.zip")),"Oversized breadcrumb file escaped export cap");
            });
            Console.WriteLine(passed+" shared launcher UI groups passed.");return 0;
        }finally{Directory.Delete(root,true);}
    }
}
