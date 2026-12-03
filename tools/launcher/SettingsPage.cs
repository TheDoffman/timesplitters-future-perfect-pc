using System;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Threading;
using System.Threading.Tasks;

#if MACOS || LINUX
using Avalonia;
using Avalonia.Controls;
using Avalonia.Controls.Primitives;
using Avalonia.Layout;
using Avalonia.Media;
using Avalonia.Automation;
using UIElement = Avalonia.Controls.Control;
using Brush = Avalonia.Media.IBrush;
using FontWeights = Avalonia.Media.FontWeight;
#else
using System.Windows.Automation;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
#endif

namespace TimeSplitters.Launcher
{
    // One layout policy shared by WPF and Avalonia; fields stay mounted while cards collapse.
    public sealed class SettingsTiles : Panel
    {
        public int ColumnCount {get;private set;}
        public SettingsTiles(string name){Name=name;}
        public void Reflow(){InvalidateMeasure();}
        Size LayoutCards(double width,bool measure)
        {
            if(Double.IsInfinity(width))width=860;
            width=Math.Max(0,width);ColumnCount=width>=720&&Children.Count>1?2:1;
            double tile=Math.Max(0,(width-(ColumnCount-1)*12)/ColumnCount);double[] bottom=new double[ColumnCount];int localColumn=0;
            foreach(UIElement child in Children) {
                var border=child as Border;bool bindings=border!=null&&Object.Equals(border.Tag,"bindings");bool wide=child is TextBlock||(bindings&&border.Child is Expander&&((Expander)border.Child).IsExpanded);
                int column=ColumnCount==2&&bottom[1]<bottom[0]?1:0;
                if(border!=null&&Object.Equals(border.Tag,"local"))localColumn=column;
                if(bindings&&!wide)column=localColumn;
                double y=wide?bottom.Max():bottom[column],w=wide?width:tile;
                if(measure)child.Measure(new Size(w,Double.PositiveInfinity));
                else child.Arrange(new Rect(wide?0:column*(tile+12),y,w,child.DesiredSize.Height));
                if(wide)for(int i=0;i<ColumnCount;i++)bottom[i]=y+child.DesiredSize.Height;
                else bottom[column]=y+child.DesiredSize.Height;
            }
            return new Size(width,bottom.Max());
        }
        protected override Size MeasureOverride(Size availableSize){return LayoutCards(availableSize.Width,true);}
        protected override Size ArrangeOverride(Size finalSize){LayoutCards(finalSize.Width,false);return finalSize;}
    }
    public sealed class SettingsPage
    {
        public readonly Grid View;
        readonly DockPanel layout;
        readonly Border overlay;
        readonly Border footerBorder;
        readonly TabControl tabs;
        public event Action Saved, Cancelled;
        public event Action<bool> TextureBusyChanged;
        readonly bool texturePreview;
        readonly TextureUpdateCheck textureUpdatesState;
        TextBlock textureStatus, textureDetails;
        Border textureBadge;
        Button textureCheck, textureInstall, textureVerify;
        CheckBox textureUpdates, enhancedAudio, spatialAudio, extendedGunfire, environmentalAudio, ambientAudio;
        TextureRelease textureAvailable;
        long textureDownloadBytes;
        bool textureBusy;
        readonly string root;
        readonly GameSettings model;
        readonly TextBlock status;
        readonly Button save;
        string savedDraft;
        Slider PercentSlider(StackPanel section,string label,int minimum,int maximum,int value,string name)
        {
            var row=new DockPanel();var caption=Text(value+"%",14);caption.MinWidth=48;caption.TextAlignment=TextAlignment.Right;caption.VerticalAlignment=VerticalAlignment.Center;caption.Margin=new Thickness(0);
            DockPanel.SetDock(caption,Dock.Right);row.Children.Add(caption);
            var slider=new Slider {Name=name,Minimum=minimum,Maximum=maximum,Value=value,TickFrequency=5,IsSnapToTickEnabled=true,SmallChange=5,LargeChange=10,MinWidth=100,MaxWidth=360,Margin=new Thickness(0,6,12,6)};
            AutomationProperties.SetName(slider,label+" in percent");Ui.ValueChanged(slider,()=>caption.Text=((int)Math.Round(slider.Value))+"%");row.Children.Add(slider);Field(section,label,row);return slider;
        }
        readonly Slider fov;
        readonly Slider crosshairSize;
        readonly Slider[] audioVolumes=new Slider[6];
        readonly CheckBox dialogueFocus;
        readonly ComboBox impactRange;
        readonly TextBox sensitivity, width, height, discordId;
        readonly CheckBox enabled, invert, fullscreen, vrr, vsync, fps, skipSplashes, developerTools, discordEnabled, enhancedTextures, ambientOcclusion, shaderCache, mapMakerLimits, mapMakerOverlap, mapMakerStackItems;
        readonly ComboBox device, resolution, aspect, scale, filtering, frameRate, languagePack, msaa, edgeSmoothing, supersampling, renderer, mapMakerAlive;
        readonly TextBlock performanceAdvice,developerToolsShortcut;
        readonly StackPanel consoleScalePanel;
        readonly Button[,] bindingButtons = new Button[GameSettings.Actions.Length,GameSettings.BindingSlots];
        static readonly string[] Devices = { "keyboard", "gamepad:0", "gamepad:1", "gamepad:2", "gamepad:3", "none" };
        static Brush ColorBrush(byte r,byte g,byte b) { var brush=new SolidColorBrush(Color.FromRgb(r,g,b));Ui.Freeze(brush);return brush; }
        static readonly Brush Ink = ColorBrush(228,237,245);
        static readonly Brush Muted = ColorBrush(180,199,216);
        static readonly Brush Accent = ColorBrush(134,205,255);
        static readonly Brush Panel = ColorBrush(21,36,53);
        static TextBlock Text(string text, int size) { var block=PageTheme.Text(text,size);block.Margin=new Thickness(0,0,0,6);return block; }
        static Button Button(string text) { return new Button { Content=text, MinHeight=30,FontSize=12,Padding=new Thickness(10,5,10,5),Margin=new Thickness(0,0,8,0) }; }
        static CheckBox Check(string text, bool value) { return new CheckBox { Content=text, IsChecked=value, Foreground=Ink, FontSize=12, Margin=new Thickness(0,4,12,4) }; }
        static TextBox Entry(string text) { return new TextBox { Text=text, MinWidth=90,MinHeight=30,Padding=new Thickness(8,4,8,4) }; }
        static ComboBox Choices(string[] choices, string selected)
        {
            var combo = new ComboBox {MinHeight=30,FontSize=12,Padding=new Thickness(8,4,8,4)};
            foreach (string choice in choices) combo.Items.Add(choice);
            if (!combo.Items.Contains(selected)) combo.Items.Add(selected);
            combo.SelectedItem=selected; return combo;
        }
        static StackPanel Section(Panel parent,string title,string description)
        {
            bool expanded=title!="Local multiplayer"&&title!="Key bindings"&&title!="Enhanced textures"&&title!="Enhanced Audio"&&title!="Developer Tools";
            var body=new StackPanel {Margin=new Thickness(0,8,0,0)};
            var header=new StackPanel();var caption=Text(title,14);caption.FontWeight=FontWeights.SemiBold;caption.Margin=new Thickness(0);header.Children.Add(caption);
            if(description.Length>0){string shortDescription=title=="Input & mouse"?"Choose your input device and camera response.":title=="Controller deadzones"?"Adjust movement and aim for each player.":title=="Local multiplayer"?"Assign devices to players 2–4.":title=="Key bindings"?"Click a slot, then press a key or mouse button.":title=="Volume"?"Balance game audio; 100% keeps the original mix.":title=="Listening options"?"Clearer speech and softer peaks.":description;
                var summary=Text(shortDescription,11);summary.Foreground=Muted;summary.TextWrapping=TextWrapping.NoWrap;summary.TextTrimming=TextTrimming.CharacterEllipsis;summary.Margin=new Thickness(0,3,0,0);Ui.Tip(summary,description);header.Children.Add(summary);}
            var expander=new Expander {Header=header,Content=body,IsExpanded=expanded,Foreground=Ink,HorizontalContentAlignment=HorizontalAlignment.Stretch,
                Name="Settings"+String.Concat(title.Where(Char.IsLetterOrDigit))+"Section"};
            AutomationProperties.SetName(expander,title);
            var card=PageTheme.Card(expander);card.Padding=new Thickness(12);card.VerticalAlignment=VerticalAlignment.Top;card.Margin=new Thickness(0,0,0,12);
            if(title=="Key bindings" || title=="Communications")card.Tag="bindings";
            if(title=="Local multiplayer")card.Tag="local";
            parent.Children.Add(card);return body;
        }
        static ComboBox ChatChoices(int[] choices,int current,Func<int,string> label)
        {
            var combo=new ComboBox();
            foreach(int value in choices.Concat(new[]{current}).Distinct().OrderBy(v=>v)) {
                var item=new ComboBoxItem {Content=label(value),Tag=value};combo.Items.Add(item);
                if(value==current)combo.SelectedItem=item;
            }
            return combo;
        }
        static int ChatValue(ComboBox choice){return (int)((ComboBoxItem)choice.SelectedItem).Tag;}
        static void BindingHeader(Panel parent)
        {
            var bindingHead=new Grid { Margin=new Thickness(0,0,0,6) };bindingHead.ColumnDefinitions.Add(new ColumnDefinition {Width=new GridLength(200)});
            var actionHeading=PageTheme.Text("ACTION",11,"#B4C7D8");actionHeading.Margin=new Thickness(4,6,0,6);bindingHead.Children.Add(actionHeading);
            for(int slot=0;slot<GameSettings.BindingSlots;slot++){bindingHead.ColumnDefinitions.Add(new ColumnDefinition());var label=PageTheme.Text(slot==0?"PRIMARY":"ALTERNATE",11,"#B4C7D8");label.HorizontalAlignment=HorizontalAlignment.Center;Grid.SetColumn(label,slot+1);bindingHead.Children.Add(label);}parent.Children.Add(bindingHead);
        }
        static void Field(Panel parent, string label, UIElement input)
        {
            var row=new Grid {Margin=new Thickness(0,2,0,6)};row.ColumnDefinitions.Add(new ColumnDefinition {Width=new GridLength(0.40,GridUnitType.Star)});row.ColumnDefinitions.Add(new ColumnDefinition {Width=new GridLength(0.60,GridUnitType.Star)});
            var caption=Text(label,12);caption.Foreground=Muted;caption.VerticalAlignment=VerticalAlignment.Center;caption.Margin=new Thickness(0,0,10,0);
            var combo=input as ComboBox;if(combo!=null){combo.MinHeight=30;combo.FontSize=12;}
            row.Children.Add(caption);Grid.SetColumn(input,1);row.Children.Add(input);parent.Children.Add(row);AutomationProperties.SetLabeledBy(input,caption);
        }
        static Grid Columns(Panel parent)
        {
            var grid=new Grid();grid.RowDefinitions.Add(new RowDefinition {Height=GridLength.Auto});grid.RowDefinitions.Add(new RowDefinition {Height=GridLength.Auto});parent.Children.Add(grid);return grid;
        }
        static StackPanel Column(Grid grid,int index)
        {var panel=new StackPanel();Grid.SetRow(panel,index);grid.Children.Add(panel);return panel;}
        static ScrollViewer Scroll(UIElement content) { return new ScrollViewer { VerticalScrollBarVisibility=ScrollBarVisibility.Auto, HorizontalScrollBarVisibility=ScrollBarVisibility.Disabled, Content=content, Padding=new Thickness(0,0,12,0) }; }
        public SettingsPage(ResourceDictionary resources, string root, bool preview,TextureUpdateCheck textureUpdatesState=null)
        {
            this.root=root;texturePreview=preview;this.textureUpdatesState=textureUpdatesState??new TextureUpdateCheck(root);
            if(textureUpdatesState==null)this.textureUpdatesState.Changed+=()=>Ui.Post(RefreshTextureCheck);
            string inherited = Ui.InheritedSettings(preview);
            model=GameSettings.Load(root, inherited);
            View=new Grid { Background=PageTheme.Brush("#071321"), Margin=new Thickness(30,24,30,18) };
            Ui.Resources(View,resources);
            Ui.Theme(View);
            Ui.Tabs(View);
            layout=new DockPanel(); View.Children.Add(layout);
            overlay=new Border { Background=new SolidColorBrush(Color.FromArgb(248,11,20,32)), BorderBrush=Accent, BorderThickness=new Thickness(1), CornerRadius=new CornerRadius(7), Padding=new Thickness(28) };
            Ui.Show(overlay,false);View.Children.Add(overlay);
            var heading=PageTheme.Header("GAME PREFERENCES","Game settings","Adjust controls, display and performance before your next launch.");
            heading.Margin=new Thickness(0);
            foreach(var item in heading.Children){var text=item as TextBlock;if(text!=null&&text.FontSize==28){text.FontSize=24;text.Margin=new Thickness(0,3,0,4);}var rule=item as Border;if(rule!=null)rule.Margin=new Thickness(0,10,0,6);}
            DockPanel.SetDock(heading,Dock.Top);layout.Children.Add(heading);
            var footer=new DockPanel { LastChildFill=true };
            footerBorder=new Border { BorderBrush=PageTheme.Brush("#294E70"),BorderThickness=new Thickness(0,1,0,0),Padding=new Thickness(0,10,0,0),Child=footer };
            DockPanel.SetDock(footerBorder,Dock.Bottom);layout.Children.Add(footerBorder);
            var actions=new StackPanel { Orientation=Orientation.Horizontal, VerticalAlignment=VerticalAlignment.Center };
            DockPanel.SetDock(actions,Dock.Right);footer.Children.Add(actions);
            var cancel=Button("Cancel"); cancel.Name="SettingsCancelButton"; cancel.Click+=(s,e)=> { if(Cancelled!=null)Cancelled(); }; actions.Children.Add(cancel);
            save=Button("Save settings"); save.Name="SettingsSaveButton";save.Margin=new Thickness(0);PageTheme.Primary(save);save.Click+=(s,e)=>Save();actions.Children.Add(save);
            status=Text("Home keeps your draft. Save when you’re ready.",12);status.Foreground=Muted;status.Margin=new Thickness(0,0,16,0);status.VerticalAlignment=VerticalAlignment.Center;footer.Children.Add(status);
            tabs=new TabControl { Background=Brushes.Transparent,BorderThickness=new Thickness(0), Margin=new Thickness(0,8,0,12) };layout.Children.Add(tabs);
            var controls=new SettingsTiles("ControlsCards");

            var input=Section(controls,"Input & mouse","Choose your input device and adjust how the camera responds.");
            var inputColumns=Columns(input);var inputLeft=Column(inputColumns,0);var inputRight=Column(inputColumns,1);
            var deviceLabels=new[]{"Keyboard & mouse","Controller 1","Controller 2","Controller 3","Controller 4","Automatic"};
            device=Choices(deviceLabels,deviceLabels[Array.IndexOf(Devices,model.Device.Replace("xinput:","gamepad:"))]);Field(inputLeft,"Player 1 input device",device);
            var local=Section(controls,"Local multiplayer","Assign one device to each player. Keyboard & mouse belongs to Player 1. Choose the player count in the game's multiplayer menu.");
            local.Children.Add(Text("At the profile screen, additional controllers join in the order they press Start. No device setup is required to join.",12));
            for(int player=1;player<4;player++) {
                var choices=Choices(deviceLabels.Skip(1).ToArray(),deviceLabels[Array.IndexOf(Devices,model.PlayerDevice(player))]);
                choices.Name="Player"+(player+1)+"Device";localDevices[player-1]=choices;
                Field(local,"Player "+(player+1),choices);
                choices.SelectionChanged+=(s,e)=>RefreshSaveState();
            }
            sensitivity=Entry(model.Sensitivity.ToString("G",CultureInfo.InvariantCulture));sensitivity.Name="MouseSensitivity";Field(inputRight,"Mouse sensitivity · 0.001–10",sensitivity);
            var mouse=new WrapPanel();enabled=Check("Mouse look",model.MouseEnabled);invert=Check("Invert vertical look",model.InvertY);mouse.Children.Add(enabled);mouse.Children.Add(invert);input.Children.Add(mouse);
            var stickSettings=Section(controls,"Controller deadzones","Tune movement and aiming independently. Lower values respond sooner; increase them if a stick drifts. Game changes apply immediately; launcher changes apply on the next launch.");
            for(int player=0;player<4;player++) {
                var playerSettings=new StackPanel();
                var playerSection=PageTheme.Details(stickSettings,"Player "+(player+1),playerSettings);
                playerSection.Name="Player"+(player+1)+"DeadzoneSection";
                playerSection.IsExpanded=player==0;
                for(int axis=0;axis<2;axis++) {
                    int index=player;bool aim=axis==1;
                    int percent=(model.ControllerDeadzone(player,aim)*100+16383)/32767;
                    string name="Player"+(player+1)+(aim?"AimDeadzone":"MovementDeadzone");
                    string label="Player "+(player+1)+(aim?" aim":" movement");
                    var row=new DockPanel();
                    var value=Text(percent.ToString(CultureInfo.InvariantCulture)+"%",13);
                    value.Name=name+"Value";value.Width=48;value.TextAlignment=TextAlignment.Right;
                    value.VerticalAlignment=VerticalAlignment.Center;value.Margin=new Thickness(0);
                    DockPanel.SetDock(value,Dock.Right);row.Children.Add(value);
                    var slider=new Slider {Name=name,Minimum=0,Maximum=100,Value=percent,
                        TickFrequency=1,IsSnapToTickEnabled=true,SmallChange=1,LargeChange=10,
                        MinWidth=100,Margin=new Thickness(0,4,12,4),VerticalAlignment=VerticalAlignment.Center};
                    AutomationProperties.SetName(slider,label+" deadzone percent");
                    controllerDeadzones[player*2+axis]=slider;row.Children.Add(slider);
                    Field(playerSettings,aim?"Aiming":"Movement",row);
                    Ui.ValueChanged(slider,()=>{
                        int selected=(int)Math.Round(slider.Value);
                        value.Text=selected.ToString(CultureInfo.InvariantCulture)+"%";
                        model.SetControllerDeadzone(index,aim,(selected*32767+50)/100);RefreshSaveState();
                    });
                }
            }
            var localCard=controls.Children[1];controls.Children.RemoveAt(1);controls.Children.Add(localCard);
            var bindings=Section(controls,"Key bindings","Select a slot, then press a key or mouse button. Mouse wheel is supported. Chat shortcuts are in Communications.");
            var communications=Section(controls,"Communications","Change All Chat and Team Chat for online lobbies and matches. Choose a primary or alternate slot, then press a key or mouse button.");
            BindingHeader(bindings);BindingHeader(communications);
            for (int i=0;i<GameSettings.Actions.Length;i++)
            {
                var row=new Grid { Margin=new Thickness(0,0,0,3), Background=i%2==0?PageTheme.Brush("#172B3F"):Brushes.Transparent };
                row.ColumnDefinitions.Add(new ColumnDefinition { Width=new GridLength(200) });
                var label=Text(GameSettings.Labels[i],12);label.VerticalAlignment=VerticalAlignment.Center;label.Margin=new Thickness(8,7,8,7);row.Children.Add(label);
                for (int j=0;j<GameSettings.BindingSlots;j++)
                {
                    row.ColumnDefinitions.Add(new ColumnDefinition());
                    int action=i,slot=j;var button=Button("");button.Name="Binding_"+GameSettings.Actions[i]+"_"+j;AutomationProperties.SetName(button,GameSettings.Labels[i]+(j==0?" primary binding":" alternate binding"));button.FontSize=11;button.MinHeight=32;button.Padding=new Thickness(5,7,5,7);button.Margin=new Thickness(3);button.Background=PageTheme.Brush("#10243B");button.BorderBrush=PageTheme.Brush("#365069");Ui.Tip(button,GameSettings.Labels[i]+", binding "+(j+1));
                    button.Click+=(s,e)=>Capture(action,slot);Grid.SetColumn(button,j+1);row.Children.Add(button);bindingButtons[i,j]=button;
                }
                bool chat=GameSettings.Actions[i]=="chat_all" || GameSettings.Actions[i]=="chat_team";
                (chat?communications:bindings).Children.Add(row);
            }
            var chatAppearance=new StackPanel();
            chatTextSize=ChatChoices(GameSettings.ChatTextSizes,model.ChatTextSize,v=>v+"%");chatTextSize.Name="ChatTextSize";
            chatOpacity=ChatChoices(GameSettings.ChatBackgroundOpacities,model.ChatBackgroundOpacity,v=>((v*100+127)/255)+"%");chatOpacity.Name="ChatBackgroundOpacity";
            chatDuration=ChatChoices(GameSettings.ChatMessageDurations,model.ChatMessageDuration,v=>v+" seconds");chatDuration.Name="ChatMessageDuration";
            Field(chatAppearance,"Text size",chatTextSize);Field(chatAppearance,"Background opacity",chatOpacity);Field(chatAppearance,"Message duration",chatDuration);
            var resetChat=Button("Restore chat appearance");resetChat.Name="ResetChatAppearance";
            resetChat.Click+=(s,e)=> {
                foreach(var choice in new[]{chatTextSize,chatOpacity,chatDuration}) {
                    int value=choice==chatTextSize?100:choice==chatOpacity?185:10;
                    choice.SelectedItem=choice.Items.Cast<ComboBoxItem>().Single(i=>(int)i.Tag==value);
                }
            };
            PageTheme.Details(communications,"Chat appearance",chatAppearance,resetChat,Text("Recent messages fade individually. Opening chat shows history. Tab switches All/Team while typing.",12)).Name="ChatAppearanceDetails";
            var reset=Button("Restore default controls");reset.Margin=new Thickness(0,16,0,0);reset.HorizontalAlignment=HorizontalAlignment.Left;
            reset.Click+=(s,e)=>Confirm("Restore default controls?","Replace Player 1 bindings and mouse settings with the defaults? Changes apply only when you save.","Restore defaults",()=> { model.ResetControls(); sensitivity.Text="0.10"; enabled.IsChecked=true; invert.IsChecked=false; device.SelectedIndex=0; RefreshBindings(); });
            bindings.Children.Add(reset);tabs.Items.Add(new TabItem { Header="Controls",Content=Scroll(controls) });
            var graphics=new SettingsTiles("GraphicsCards");
            var texturePanel=new StackPanel();
            var textures=Section(texturePanel,"Enhanced textures","Optional pack. Original textures are always available.");
            var textureBadges=new WrapPanel {Margin=new Thickness(0,0,0,10)};textures.Children.Add(textureBadges);
            var betaBadge=PageTheme.Badge("Beta",StatusTone.Warning);betaBadge.Margin=new Thickness(0,0,8,0);textureBadges.Children.Add(betaBadge);
            textureBadge=PageTheme.Badge("Not checked",StatusTone.Neutral);textureBadge.Name="TextureHealthBadge";textureBadges.Children.Add(textureBadge);
            enhancedTextures=Check("Use enhanced textures (Beta)",model.EnhancedTextures);enhancedTextures.Name="EnhancedTextures";
            textures.Children.Add(enhancedTextures);
            var textureHint=Text("Beta: incomplete and may contain visual issues.",12);
            textureHint.Name="EnhancedTexturesHint";textures.Children.Add(textureHint);
            textureStatus=Text(TexturePack.Summary(root),12);textureStatus.Name="TexturePackStatus";textures.Children.Add(textureStatus);
            textureDetails=Text("",12);textureDetails.Name="TexturePackDetails";textures.Children.Add(textureDetails);UpdateTextureDetails();
            Ui.CheckedChanged(enhancedTextures,UpdateTextureDetails);
            textureUpdates=Check("Check for texture updates when the launcher opens",TextureDownload.OptedIn(root));textureUpdates.Name="TextureUpdateChecks";
            textureUpdates.Click+=async(s,e)=> {if(texturePreview)return;try{TextureDownload.SetOptedIn(root,textureUpdates.IsChecked==true);if(textureUpdates.IsChecked==true)await this.textureUpdatesState.StartIfOptedIn();}catch(Exception ex){textureStatus.Text=ex.Message;}};

            var textureActions=new WrapPanel();textures.Children.Add(textureActions);
            textureCheck=Button("Check texture downloads");textureCheck.Name="CheckTexturePack";textureCheck.Margin=new Thickness(0,0,6,6);textureActions.Children.Add(textureCheck);
            textureInstall=Button("Download / update textures");textureInstall.Name="DownloadTexturePack";textureInstall.IsEnabled=false;textureInstall.Margin=new Thickness(0,0,6,6);textureActions.Children.Add(textureInstall);
            textureVerify=Button("Verify textures");textureVerify.Name="VerifyTexturePack";textureVerify.Margin=new Thickness(0,0,6,6);textureActions.Children.Add(textureVerify);
            textureCheck.Click+=async(s,e)=>await CheckTextureUpdates();
            textureVerify.Click+=async(s,e)=>await VerifyTextures();
            textureInstall.Click+=(s,e)=> {
                if(textureAvailable==null || textureBusy)return;
                Confirm("Install enhanced textures?",TextureDownload.Description(textureAvailable,textureDownloadBytes)+" Automatic update checks will be enabled; downloads always require your confirmation.","Download / update",async()=>await InstallTextures());
            };
            PageTheme.Details(textures,"Texture help & update options",textureUpdates,
                Text("Save the Enhanced toggle for your next launch. Downloads and update checks apply immediately.",12),
                Text("Missing replacements use original textures. F10 switches Classic/Enhanced for the current session.",12)).Name="TextureHelpDetails";
            var display=Section(graphics,"Display","Output size for the game. Your desktop stays unchanged.");
            var displayColumns=Columns(display);var displayLeft=Column(displayColumns,0);var displayRight=Column(displayColumns,1);
            var sizes=DisplayModes.Primary(model.Width,model.Height).Where(m=>model.SupportsResolution(m.Width,m.Height) || (m.Automatic && model.Width==1 && model.Height==1)).ToList();
            aspect=new ComboBox { Name="AspectRatio" };
            foreach(var ratio in DisplayModes.Aspects.Where(r=>r.Label!="Auto" || model.CanAutoResolution))aspect.Items.Add(ratio);
            aspect.SelectedIndex=0;Field(displayLeft,"Aspect ratio",aspect);Ui.Tip(aspect,"Filters the resolution list by screen shape and selects a matching size.");
            resolution=new ComboBox { Name="OutputResolution" };
            foreach(var mode in sizes) resolution.Items.Add(mode);
            resolution.SelectedItem=sizes.FirstOrDefault(m=>m.Width==model.Width && m.Height==model.Height);
            var selector=new DockPanel();
            var previous=Button("‹");previous.Width=32;previous.Padding=new Thickness(0);previous.Margin=new Thickness(0,0,6,0);Ui.Tip(previous,"Previous resolution");
            AutomationProperties.SetName(previous,"Previous resolution");
            var next=Button("›");next.Width=32;next.Padding=new Thickness(0);next.Margin=new Thickness(6,0,0,0);Ui.Tip(next,"Next resolution");
            AutomationProperties.SetName(next,"Next resolution");
            previous.Click+=(s,e)=>resolution.SelectedIndex=(resolution.SelectedIndex+resolution.Items.Count-1)%resolution.Items.Count;
            next.Click+=(s,e)=>resolution.SelectedIndex=(resolution.SelectedIndex+1)%resolution.Items.Count;
            DockPanel.SetDock(previous,Dock.Left); selector.Children.Add(previous);
            DockPanel.SetDock(next,Dock.Right); selector.Children.Add(next); selector.Children.Add(resolution);
            Field(displayRight,"Output resolution",selector);
            var custom=new StackPanel { Margin=new Thickness(0,12,0,0) };var dimensions=Columns(custom);
            width=Entry(model.Width.ToString());height=Entry(model.Height.ToString());Field(Column(dimensions,0),"Width",width);Field(Column(dimensions,1),"Height",height);
            var customHint=Text("Use a supported custom size, or 0 × 0 for the original console resolution.",12);customHint.Foreground=Muted;custom.Children.Add(customHint);
            var customSize=new Expander { Header="Custom resolution",Foreground=Ink,FontSize=12,Content=custom,Margin=new Thickness(0,2,0,12) };display.Children.Add(customSize);
            Ui.Show(customSize,model.Width!=1 || model.Height!=1);
            if(!model.CanAutoResolution && model.Width==1 && model.Height==1)display.Children.Add(Text("Auto is saved for a newer game build. This older game uses its original resolution; choose a manual size here to change it.",12));

            resolution.SelectionChanged+=(s,e)=> { var selected=resolution.SelectedItem as DisplayMode; if(selected!=null) { width.Text=selected.Width.ToString(); height.Text=selected.Height.ToString(); Ui.Show(customSize,!selected.Automatic); } };
            var ratioValue=Text("Current ratio: "+DisplayModes.RatioLabel(model.Width,model.Height),12);ratioValue.Name="CurrentAspectRatio";ratioValue.Foreground=Accent;display.Children.Add(ratioValue);
            PageTheme.Details(display,"How resolution works",Text("Auto follows the display in fullscreen or the window size in windowed mode. Choose a manual size to keep a fixed output resolution.",12)).Name="ResolutionHelpDetails";
            Action updateRatio=()=> {
                int w,h;ratioValue.Text=Int32.TryParse(width.Text,out w)&&Int32.TryParse(height.Text,out h)?"Current ratio: "+DisplayModes.RatioLabel(w,h):"Enter a valid size";
            };
            Ui.TextChanged(width,updateRatio);Ui.TextChanged(height,updateRatio);
            aspect.SelectionChanged+=(s,e)=> {
                if(aspect.SelectedIndex<0)return;
                int w,h;if(!Int32.TryParse(width.Text,out w)||!Int32.TryParse(height.Text,out h)){w=model.Width;h=model.Height;}
                var available=sizes.Where(m=>aspect.SelectedIndex==0 || DisplayModes.AspectIndex(m.Width,m.Height)==aspect.SelectedIndex).ToList();
                if(available.Count==0)return;
                var nearest=available.OrderBy(m=>Math.Abs((long)(m.Height==0?480:m.Height)-(h==0?480:h))*10000+Math.Abs((long)(m.Width==0?640:m.Width)-(w==0?640:w))).First();
                resolution.Items.Clear();foreach(var mode in available)resolution.Items.Add(mode);resolution.SelectedItem=nearest;
            };
            var fieldOfView=new DockPanel { HorizontalAlignment=HorizontalAlignment.Stretch };
            var fovValue=Text(model.VerticalFov.ToString(CultureInfo.InvariantCulture)+"°",14); fovValue.Name="VerticalFovValue";
            fovValue.MinWidth=48; fovValue.TextAlignment=TextAlignment.Right;fovValue.VerticalAlignment=VerticalAlignment.Center;fovValue.Margin=new Thickness(0);
            DockPanel.SetDock(fovValue,Dock.Right); fieldOfView.Children.Add(fovValue);
            fov=new Slider { Name="VerticalFovSlider", Minimum=GameSettings.FovMin, Maximum=GameSettings.FovMax,
                Value=model.VerticalFov, TickFrequency=1, IsSnapToTickEnabled=true, SmallChange=1, LargeChange=5,
                MinWidth=100, MaxWidth=360, Margin=new Thickness(0,6,12,6), VerticalAlignment=VerticalAlignment.Center };
            AutomationProperties.SetName(fov,"Vertical field of view in degrees");
            Ui.ValueChanged(fov,()=>fovValue.Text=((int)Math.Round(fov.Value)).ToString(CultureInfo.InvariantCulture)+"°");
            fov.IsEnabled=model.CanAdjustFov;
            fieldOfView.Children.Add(fov);
            var viewHud=new SettingsTiles("ViewHudCards");
            var camera=Section(viewHud,"Camera","");
            var cameraLeft=camera;
            Field(cameraLeft,"Vertical FOV · 40–100°",fieldOfView);
            fullscreen=Check("Fullscreen",model.Fullscreen);fullscreen.Name="BorderlessFullscreen";Ui.Tip(fullscreen,"Fill the current monitor using borderless fullscreen. Turn off for a window. Save applies this choice on the next launch; the in-game Video Options can change it while playing.");Field(displayLeft,"Window mode",fullscreen);
            var resetFov=Button("Reset FOV to 55°"); resetFov.Name="ResetFovButton";
            resetFov.IsEnabled=model.CanAdjustFov;
            resetFov.HorizontalAlignment=HorizontalAlignment.Left; resetFov.Click+=(s,e)=>fov.Value=GameSettings.FovDefault;
            cameraLeft.Children.Add(resetFov);
            if(!model.CanAdjustFov) camera.Children.Add(Text("Custom FOV requires a game release newer than v0.2.0-alpha.4. Resolution settings remain available.",12));
            var fovHint=Text("55° is the original view. Wider settings show more of the world; weapon zoom remains relative.",12);fovHint.Foreground=Muted;fovHint.Margin=new Thickness(0,10,0,4);PageTheme.Details(camera,"About field of view",fovHint);
            var timing=Section(graphics,"Frame rate","Applies after saving and restarting the game.");
            frameRate=Choices(GameSettings.NativeFrameRateLabels,GameSettings.NativeFrameRateLabels[Array.IndexOf(GameSettings.NativeFrameRates,model.NativeFps)]);
            frameRate.Name="NativeFrameRate";Field(timing,"Frame-rate target",frameRate);
            var betaNote=Text("Beta: high refresh may affect Arcade movement or firing. Use 60 FPS if affected.",12);
            betaNote.Name="NativeFrameRateBetaNote";timing.Children.Add(betaNote);
            PageTheme.Details(timing,"High-refresh requirements",Text("120 / 180 / 240 FPS require a compatible game build and use native high refresh without interpolation. Older releases cannot enable it. Your desktop refresh rate stays unchanged.",12));
            var quality=Section(graphics,"Quality & performance","");
            var qualityColumns=Columns(quality);var qualityLeft=Column(qualityColumns,0);var qualityRight=Column(qualityColumns,1);
            var advanced=new StackPanel();
            scale=Choices(Enumerable.Range(1,8).Select(i=>i.ToString()).ToArray(),model.Scale.ToString());scale.Name="ConsoleRenderScale";consoleScalePanel=new StackPanel();Field(consoleScalePanel,"Console render scale",scale);
            var superLabels=new[]{"100% (Off)","125%","150%","200%"};
            supersampling=Choices(superLabels,superLabels[model.Supersampling]);supersampling.Name="Supersampling";
            Field(advanced,"Supersampling · restart required",supersampling);
            Ui.Tip(supersampling,"Renders above the selected resolution, then downsamples. 200% draws four times the pixels. Works with Classic or Enhanced textures. Large targets use a lower effective scale.");
            filtering=Choices(new[]{"1","2","4","8","16"},model.Anisotropy.ToString());filtering.Name="AnisotropicFiltering";Field(qualityRight,"Anisotropic filtering",filtering);
            msaa=Choices(new[]{"Off","2x","4x","8x"},model.Msaa==1?"Off":model.Msaa+"x");msaa.Name="MultisampleAntialiasing";
            Field(advanced,"MSAA · restart required",msaa);
            edgeSmoothing=Choices(new[]{"Off","FXAA","SMAA"},new[]{"Off","FXAA","SMAA"}[model.PostAntiAliasing]);edgeSmoothing.Name="PostAntiAliasing";
            Field(qualityLeft,"Post-process anti-aliasing",edgeSmoothing);
            Ui.Tip(edgeSmoothing,"Choose one edge-smoothing method. Can be combined with MSAA in Advanced. Legacy OpenGL preserves the choice without applying it.");
            ambientOcclusion=Check("Ambient occlusion",model.AmbientOcclusion!=0);ambientOcclusion.Name="AmbientOcclusion";
            Ui.Tip(ambientOcclusion,"Half-resolution contact shadows. Can be combined with MSAA and post-process anti-aliasing.");qualityLeft.Children.Add(ambientOcclusion);
            shaderCache=Check("Shader cache",model.ShaderCache);shaderCache.Name="ShaderCache";
            Ui.Tip(shaderCache,"Reuses compiled shaders between launches to reduce compilation stalls.");advanced.Children.Add(shaderCache);
            vsync=Check("V-Sync",model.VSync);vsync.Name="VSync";Ui.Tip(vsync,"Synchronizes presentation with the display to reduce tearing. May increase input latency and limit FPS to the display refresh rate. Overrides the unsynchronized VRR path while on. Save applies on the next launch; in-game Apply works immediately.");Field(displayLeft,"Synchronization",vsync);
            vrr=Check("Variable refresh rate (fullscreen)",model.Vrr);vrr.Name="VariableRefreshRate";Ui.Tip(vrr,"Allows unsynchronized presentation in fullscreen. Enable VRR in your monitor and driver too; a fixed-refresh display may tear.");fps=Check("FPS / Ping",model.ShowCounter);fps.Name="FpsPingCounter";Ui.Tip(fps,"Shows FPS and, during online play, network ping in milliseconds. Also available in the in-game Video Options.");
            var clearCache=Button("Clear shader cache");clearCache.Name="ClearShaderCache";
            clearCache.Click+=(sender,args)=>{try { int count=model.ClearShaderCache();status.Text="Shader cache cleared ("+count+" files)."; } catch(Exception ex) {status.Text=ex.Message;}};
            advanced.Children.Add(clearCache);
            renderer=Choices(GameSettings.RendererLabels,GameSettings.RendererLabels[Array.IndexOf(GameSettings.Renderers,model.Renderer)]);
            renderer.Name="GraphicsRenderer";
            Ui.Tip(renderer,"Vulkan is the default. Choose OpenGL if needed. Save applies on the next launch.");
            Field(advanced,"Renderer",renderer);
            if(!model.SupportsRenderer("opengl"))advanced.Children.Add(Text("Update the game to use OpenGL.",12));
            advanced.Children.Add(consoleScalePanel);
            advanced.Children.Add(Text("Console render scale is available only at Original console resolution. Changes apply after restarting.",12));
            PageTheme.Details(quality,"Advanced",advanced).Name="AdvancedGraphics";
            var qualityToggles=new WrapPanel();qualityToggles.Children.Add(vrr);quality.Children.Add(qualityToggles);
            var hud=Section(viewHud,"HUD","");hud.Children.Add(fps);
            crosshairSize=PercentSlider(hud,"Crosshair Size",25,150,model.CrosshairSize,"CrosshairSizeSlider");
            crosshairSize.IsEnabled=model.CanAdjustCrosshair;
            if(!model.CanAdjustCrosshair)hud.Children.Add(Text("Update the game to adjust Crosshair Size.",12));
            hud.Children.Add(Text("100% keeps the original crosshair size. Scope masks remain unchanged.",12));
            performanceAdvice=Text("",12);performanceAdvice.Name="PerformanceAdvice";
            performanceAdvice.Foreground=Muted;
            frameRate.SelectionChanged+=(s,e)=>UpdatePerformanceAdvice();
            scale.SelectionChanged+=(s,e)=>UpdatePerformanceAdvice();
            supersampling.SelectionChanged+=(s,e)=>UpdatePerformanceAdvice();
            width.TextChanged+=(s,e)=>UpdatePerformanceAdvice();height.TextChanged+=(s,e)=>UpdatePerformanceAdvice();
            UpdatePerformanceAdvice();
            PageTheme.Details(quality,"Performance tips",performanceAdvice,Text("Supersampling works at every resolution. Start at 125% or 150%; 200% draws four times the pixels. The legacy console render scale applies only at Original resolution and multiplies with supersampling.",12),
                Text("VRR also needs monitor and driver support. A fixed-refresh display may tear.",12));
            graphics.Children.Add(texturePanel);
            var general=new SettingsTiles("GeneralCards");
            var developer=Section(general,"Developer Tools","Enable the in-game overlay. Its shortcut can be changed in Key bindings.");
            developerTools=Check("Enable Developer Tools",model.DeveloperToolsEnabled);developerTools.Name="DeveloperToolsEnabled";developer.Children.Add(developerTools);
            var developerWarning=Text("Warning: Usage of Developer Tools can cause instability and unintended behavior. Use with caution.",12);
            developerWarning.Name="DeveloperToolsWarning";developerWarning.Foreground=PageTheme.Brush("#E8BE78");developerWarning.Margin=new Thickness(0,6,0,4);developer.Children.Add(developerWarning);
            developerToolsShortcut=Text("",12);developerToolsShortcut.Name="DeveloperToolsShortcut";developerToolsShortcut.Foreground=Muted;developer.Children.Add(developerToolsShortcut);
            var startup=Section(general,"Startup","");
            skipSplashes=Check("Skip startup splash screens",model.SkipStartupSplashes);skipSplashes.Name="SkipStartupSplashes";startup.Children.Add(skipSplashes);
            var startupHint=Text("Story cutscenes still play.",12);startupHint.Foreground=Muted;startupHint.Margin=new Thickness(0,8,0,0);startup.Children.Add(startupHint);
            tabs.Items.Add(new TabItem { Header="Graphics", Content=Scroll(graphics) });
            RefreshBindings();
            var discord=new SettingsTiles("DiscordCards");
            var presence=Section(discord,"Discord Rich Presence","Show your game activity on Discord.");
            discordEnabled=Check("Enable Discord Rich Presence",model.DiscordEnabled);discordEnabled.Name="DiscordPresenceEnabled";presence.Children.Add(discordEnabled);
            discordId=Entry(model.DiscordApplicationId);discordId.Name="DiscordApplicationId";discordId.MaxLength=20;
            Field(presence,"Application ID",discordId);
            var discordHelp=new StackPanel();
            discordHelp.Children.Add(Text("Create an app in the Discord Developer Portal. Copy General Information → Application ID here; no bot token or secret is needed.",12));
            var portal=Button("Open Discord Developer Portal");portal.HorizontalAlignment=HorizontalAlignment.Left;
            portal.Click+=(s,e)=> { try { System.Diagnostics.Process.Start(new System.Diagnostics.ProcessStartInfo("https://discord.com/developers/applications") { UseShellExecute=true }); } catch(Exception ex) { status.Text=ex.Message; } };
            discordHelp.Children.Add(portal);
            presence.Children.Add(Text("Keep Discord open with activity sharing enabled. Applies on your next launch with a compatible game build.",12));
            PageTheme.Details(presence,"Set up Discord activity",discordHelp).Name="DiscordSetupDetails";
            tabs.Items.Add(new TabItem { Header="Discord",Content=Scroll(discord) });
            var mapmaker=new SettingsTiles("MapMakerCards");
            var limitless=Section(mapmaker,"MapMaker extensions","Optional MapMaker extensions. All off keeps the original editor.");
            mapMakerLimits=Check("Raised MapMaker limits",model.MapMakerLimits);mapMakerLimits.Name="MapMakerLimits";limitless.Children.Add(mapMakerLimits);
            limitless.Children.Add(Hint("More tiles, items, Story AI, keycards, props, turrets, teleporters and logic; sixteen floors on an 80×80 grid; any unlocked character in MapMaker Story; Story AI duplicates and linked copies; and the Clouds checkbox."));
            mapMakerOverlap=Check("Overlapping tiles",model.MapMakerOverlap);mapMakerOverlap.Name="MapMakerOverlap";limitless.Children.Add(mapMakerOverlap);
            limitless.Children.Add(Hint("Tiles can be placed over other tiles. Expect visual seams, gaps in the sky, one-way walls and AI pathing problems where pieces overlap."));
            mapMakerStackItems=Check("Stacked items",model.MapMakerStackItems);mapMakerStackItems.Name="MapMakerStackItems";limitless.Children.Add(mapMakerStackItems);
            limitless.Children.Add(Hint("Several pickups or props can share one grid cell and spawn on the same spot. Teleporters, start points and flags never stack."));
            mapMakerAlive=Choices(GameSettings.MapMakerAliveChoices.Select(GameSettings.MapMakerAliveLabel).ToArray(),GameSettings.MapMakerAliveLabel(model.MapMakerAlive));
            mapMakerAlive.Name="MapMakerAlive";Field(limitless,"Characters alive at once (MapMaker Story)",mapMakerAlive);
            limitless.Children.Add(Hint("Lower this if large MapMaker Story maps run slowly. 20 matches the original game."));
            limitless.Children.Add(Text("Maps beyond the original limits need these extensions to open and cannot be sent over System Link. Keep backups of maps you care about. Changes apply on your next game launch.",12));
            tabs.Items.Add(new TabItem { Header="MapMaker",Content=Scroll(mapmaker) });
            var audioPanel=new SettingsTiles("AudioCards");
            var volumes=Section(audioPanel,"Volume","100% preserves the original mix. These controls work with Enhanced Audio on or off.");
            for(int i=0;i<audioVolumes.Length;i++) {
                var row=new DockPanel {Margin=new Thickness(0,3,0,3)};
                var caption=Text(GameSettings.AudioVolumeLabels[i],12);caption.Width=90;caption.VerticalAlignment=VerticalAlignment.Center;caption.Margin=new Thickness(0);
                DockPanel.SetDock(caption,Dock.Left);row.Children.Add(caption);
                var value=Text(model.AudioVolumes[i].ToString(CultureInfo.InvariantCulture)+"%",13);value.VerticalAlignment=VerticalAlignment.Center;
                value.Width=48;value.TextAlignment=TextAlignment.Right;value.Margin=new Thickness(0);DockPanel.SetDock(value,Dock.Right);row.Children.Add(value);
                var slider=new Slider {Name="Audio"+GameSettings.AudioVolumeLabels[i]+"Volume",Minimum=0,Maximum=100,
                    Value=model.AudioVolumes[i],TickFrequency=1,IsSnapToTickEnabled=true,SmallChange=1,LargeChange=10,
                    MinWidth=100,Margin=new Thickness(0,4,12,4),VerticalAlignment=VerticalAlignment.Center};
                AutomationProperties.SetName(slider,GameSettings.AudioVolumeLabels[i]+" volume percent");
                Ui.ValueChanged(slider,()=>{value.Text=((int)Math.Round(slider.Value)).ToString(CultureInfo.InvariantCulture)+"%";RefreshSaveState();});
                AutomationProperties.SetLabeledBy(slider,caption);
                audioVolumes[i]=slider;row.Children.Add(slider);volumes.Children.Add(row);
            }
            PageTheme.Details(volumes,"About the volume channels",Text("Requires an audio-overhaul game build. Dialogue controls separately played speech; speech mixed into music or movies follows that track's volume.",12));
            var listening=Section(audioPanel,"Listening options","Optional controls for clearer speech and softer peaks. Both default to Original/OFF.");
            dialogueFocus=Check("Dialogue focus",model.DialogueFocus);dialogueFocus.Name="DialogueFocus";
            listening.Children.Add(dialogueFocus);
            Ui.Tip(dialogueFocus,"Lowers music, effects and ambience during separately played dialogue. Muted or paused dialogue does not trigger it.");
            impactRange=Choices(GameSettings.ImpactRangeLabels,GameSettings.ImpactRangeLabels[model.ImpactRange]);impactRange.Name="ImpactRange";
            Field(listening,"Impact range",impactRange);
            PageTheme.Details(listening,"How listening options work",Text("Reduced and Night soften effects, ambience and premixed music/movies. Separate dialogue stays unchanged. Original preserves the authored range.",12));
            var audio=Section(audioPanel,"Enhanced Audio","Optional positional audio and ambience improvements.");
            enhancedAudio=Check("Enhanced Audio (Beta)",model.EnhancedAudio);enhancedAudio.Name="EnhancedAudio";audio.Children.Add(enhancedAudio);
            spatialAudio=Check("Stereo positioning",model.SpatialAudio);spatialAudio.Name="SpatialAudio";audio.Children.Add(spatialAudio);
            extendedGunfire=Check("Extended gunfire range",model.ExtendedGunfire);extendedGunfire.Name="ExtendedGunfire";audio.Children.Add(extendedGunfire);
            environmentalAudio=Check("Environmental filtering",model.EnvironmentalAudio);environmentalAudio.Name="EnvironmentalAudio";audio.Children.Add(environmentalAudio);
            ambientAudio=Check("Background ambience processing",model.AmbientAudio);ambientAudio.Name="AmbientAudio";audio.Children.Add(ambientAudio);
            var audioHint=Text("Beta: directional world effects, wall filtering and a softer background ambience mix. Requires a game build with Enhanced Audio support.",12);
            audioHint.Name="EnhancedAudioBetaNote";audioHint.Foreground=Muted;audio.Children.Add(audioHint);
            audio.Children.Add(Text("Individual controls require an audio-overhaul game build. Switching Enhanced Audio OFF keeps your individual choices.",12));
            Action audioEnabled=()=>{foreach(var child in new[]{spatialAudio,extendedGunfire,environmentalAudio,ambientAudio})child.IsEnabled=enhancedAudio.IsChecked==true;};
            Ui.CheckedChanged(enhancedAudio,audioEnabled);audioEnabled();
            audio.Children.Add(Text("Defaults OFF. Shares the in-game Audio Options preference. Save before launch; you can also switch it live from the game's audio menu.",12));
            var language=Section(audioPanel,"Game language","Select one complete language pack for your next launch.");
            languagePack=Choices(GameSettings.LanguagePackLabels,GameSettings.LanguagePackLabels[Array.IndexOf(GameSettings.LanguagePacks,model.LanguagePack)]);
            languagePack.Name="LanguagePack";Field(language,"Language pack",languagePack);
            var languageHint=Text("Uses the language packs included in your imported game data. The game applies the selected language to voices and text together. Save and restart to apply.",12);
            languageHint.Name="LanguagePackNote";language.Children.Add(languageHint);
            if(!model.CanSelectLanguagePack)language.Children.Add(Text("Update the game to enable language-pack selection. Your saved choice is kept.",12));
            tabs.Items.Add(new TabItem {Header="Audio & language",Content=Scroll(audioPanel)});
            tabs.Items.Add(new TabItem { Header="View & HUD",Content=Scroll(viewHud) });
            tabs.Items.Add(new TabItem { Header="General",Content=Scroll(general) });
            RefreshTextureCheck();
            foreach(TabItem tab in tabs.Items){tab.Padding=new Thickness(10,8,10,8);tab.MinHeight=36;}
            foreach(var cards in new[]{controls,graphics,viewHud,general,discord,audioPanel})cards.Reflow();
            foreach(var entry in new[]{sensitivity,width,height,discordId})Ui.TextChanged(entry,RefreshSaveState);
            foreach(var check in new[]{mapMakerLimits,mapMakerOverlap,mapMakerStackItems,enabled,invert,fullscreen,vrr,vsync,fps,skipSplashes,developerTools,discordEnabled,enhancedTextures,enhancedAudio,spatialAudio,extendedGunfire,environmentalAudio,ambientAudio,dialogueFocus,ambientOcclusion,shaderCache})Ui.CheckedChanged(check,RefreshSaveState);
            foreach(var choice in new[]{mapMakerAlive,device,scale,filtering,frameRate,languagePack,msaa,edgeSmoothing,supersampling,impactRange,renderer,chatTextSize,chatOpacity,chatDuration})choice.SelectionChanged+=(s,e)=>RefreshSaveState();
            Ui.ValueChanged(fov,RefreshSaveState);
            Ui.ValueChanged(crosshairSize,RefreshSaveState);
        }
        ComboBox chatTextSize,chatOpacity,chatDuration;
        readonly ComboBox[] localDevices=new ComboBox[3];
        readonly Slider[] controllerDeadzones=new Slider[8];
        string Draft()
        {
            return Json.Encode(new object[]{sensitivity.Text,width.Text,height.Text,discordId.Text,
                enabled.IsChecked,invert.IsChecked,fullscreen.IsChecked,vrr.IsChecked,vsync.IsChecked,fps.IsChecked,ambientOcclusion.IsChecked,shaderCache.IsChecked,
                skipSplashes.IsChecked,developerTools.IsChecked,discordEnabled.IsChecked,enhancedTextures.IsChecked,enhancedAudio.IsChecked,
                spatialAudio.IsChecked,extendedGunfire.IsChecked,environmentalAudio.IsChecked,ambientAudio.IsChecked,
                audioVolumes.Select(slider=>(int)Math.Round(slider.Value)).ToArray(),
                dialogueFocus.IsChecked,impactRange.SelectedIndex,renderer.SelectedIndex,ChatValue(chatTextSize),ChatValue(chatOpacity),ChatValue(chatDuration),
                mapMakerLimits.IsChecked,mapMakerOverlap.IsChecked,mapMakerStackItems.IsChecked,mapMakerAlive.SelectedIndex,
                controllerDeadzones.Select(x=>(int)Math.Round(x.Value)).ToArray(),device.SelectedIndex,localDevices.Select(x=>x.SelectedIndex).ToArray(),scale.SelectedIndex,filtering.SelectedIndex,frameRate.SelectedIndex,languagePack.SelectedIndex,msaa.SelectedIndex,edgeSmoothing.SelectedIndex,supersampling.SelectedIndex,
                (int)Math.Round(fov.Value),(int)Math.Round(crosshairSize.Value),Enumerable.Range(0,GameSettings.Actions.Length).Select(i=>model.Binding(i)).ToArray()});
        }
        void RefreshSaveState()
        {
            if(savedDraft==null)return;
            save.IsEnabled=Draft()!=savedDraft;
            status.Foreground=save.IsEnabled?Muted:Accent;
            status.Text=save.IsEnabled?"Unsaved changes. Save to apply on your next launch.":"Settings saved. Changes apply on your next launch.";
        }
        static TextBlock Hint(string text) { var hint=Text(text,12);hint.Foreground=Muted;hint.Margin=new Thickness(28,0,0,8);return hint; }
        static string KeyName(string token) { return GameSettings.BindingLabel(token); }
        void RefreshBindings() { for(int i=0;i<GameSettings.Actions.Length;i++) { var keys=model.Binding(i); for(int j=0;j<GameSettings.BindingSlots;j++) { bindingButtons[i,j].Content=KeyName(keys[j]);bindingButtons[i,j].Foreground=KeyName(keys[j])=="Unbound"?Muted:Ink; } } UpdateDeveloperToolsShortcut();RefreshSaveState(); }
        void UpdateDeveloperToolsShortcut()
        {
            if(developerToolsShortcut==null)return;
            var names=model.Binding(Array.IndexOf(GameSettings.Actions,"developer_tools")).Select(KeyName).Where(name=>name!="Unbound").ToArray();
            developerToolsShortcut.Text="Press "+(names.Length>0?String.Join(" / ",names):"the shortcut (currently unbound)")+" to open";
        }
        public void SelectTab(int index) { tabs.SelectedIndex=index; }
        void UpdateTextureDetails()
        {
            textureDetails.Text="Installed pack: "+TextureDownload.InstalledVersion(root)+" · Available: "+
                (textureAvailable==null?"Not checked":textureAvailable.Version)+
                "\nNext launch (saved): "+(model.EnhancedTextures?"Enhanced textures (Beta)":"Original textures")+
                (enhancedTextures.IsChecked==model.EnhancedTextures?"":" · selection has unsaved changes");
        }
        async Task VerifyTextures()
        {
            if(textureBusy||textureUpdatesState.IsChecking)return;if(texturePreview){textureStatus.Text="Preview only. No textures were checked or changed.";return;}
            await TextureOperation(async token=> {
                using(var client=new ReleaseClient()) {
                    if(textureAvailable==null)textureAvailable=await TextureDownload.Check(client,token);
                    var result=await Task.Run(()=>TextureDownload.Verify(root,textureAvailable,token),token);
                    textureDownloadBytes=result.DownloadBytes;textureUpdatesState.Verified(textureAvailable,result.DownloadBytes);textureInstall.IsEnabled=result.DownloadBytes>0;textureStatus.Text=result.Summary;
                    PageTheme.SetBadge(textureBadge,result.Missing+result.Changed==0?"Verified":"Needs attention",result.Missing+result.Changed==0?StatusTone.Success:StatusTone.Warning);
                }
            },"Verifying installed textures…");
        }
        public void RefreshTextureCheck()
        {
            if(textureBusy)return;
            textureCheck.IsEnabled=!textureUpdatesState.IsChecking;textureVerify.IsEnabled=!textureUpdatesState.IsChecking;
            textureInstall.IsEnabled=!textureUpdatesState.IsChecking&&textureUpdatesState.Release!=null&&textureUpdatesState.DownloadBytes>0;
            if(!textureUpdatesState.IsChecking&&!textureUpdatesState.HasChecked)return;
            textureAvailable=textureUpdatesState.Release;textureDownloadBytes=textureUpdatesState.DownloadBytes;
            textureStatus.Text=textureUpdatesState.Details;
            PageTheme.SetBadge(textureBadge,textureUpdatesState.IsChecking?"Checking…":textureAvailable==null?"Check unavailable":textureDownloadBytes==0?"Up to date":"Download available",textureUpdatesState.IsChecking?StatusTone.Info:textureAvailable==null?StatusTone.Warning:textureDownloadBytes==0?StatusTone.Success:StatusTone.Info);
            UpdateTextureDetails();
        }
        public async Task CheckTextureUpdates()
        {
            if(textureBusy)return;
            if(texturePreview){textureStatus.Text="Preview only. Download checks run in the installed launcher.";return;}
            await textureUpdatesState.CheckAsync();RefreshTextureCheck();
        }
        async Task InstallTextures()
        {
            if(textureBusy || textureUpdatesState.IsChecking || textureAvailable==null)return;
            await TextureOperation(async token=> {
                TextureDownload.SetOptedIn(root,true);textureUpdates.IsChecked=true;
                using(var client=new ReleaseClient())await TextureDownload.Install(root,client,textureAvailable,
                    new Progress<string>(message=>textureProgress.Text=message),token);
                textureUpdatesState.Installed(textureAvailable);
                textureStatus.Text="Pack "+textureAvailable.Version+" installed. "+TexturePack.Summary(root);
                textureInstall.IsEnabled=false;PageTheme.SetBadge(textureBadge,"Installed",StatusTone.Success);
            },"Downloading enhanced textures…");
        }
        TextBlock textureProgress;
        async Task TextureOperation(Func<CancellationToken,Task> operation,string message)
        {
            textureBusy=true;if(TextureBusyChanged!=null)TextureBusyChanged(true);
            using(var cancel=new CancellationTokenSource()) {
                var content=Prompt(message,"Existing textures, saves and settings are kept. You can cancel and resume later.");
                textureProgress=Text(message,14);content.Children.Add(textureProgress);
                var button=Button("Cancel");button.Name="CancelTextureDownload";content.Children.Add(button);
                button.Click+=(s,e)=>{cancel.Cancel();button.IsEnabled=false;};
                try { await operation(cancel.Token); }
                catch(OperationCanceledException){textureStatus.Text="Cancelled. Completed parts are kept; retry to resume. Your installed pack remains available.";}
                catch(Exception ex){textureStatus.Text="Texture update: "+ex.Message+" Your installed pack remains available.";PageTheme.SetBadge(textureBadge,"Check incomplete",StatusTone.Warning);}
                finally {textureBusy=false;DismissPrompt();UpdateTextureDetails();if(TextureBusyChanged!=null)TextureBusyChanged(false);}
            }
        }
        public void DismissPrompt()
        {
            if(textureBusy)return;
            Ui.Show(overlay,false); overlay.Child=null; layout.IsEnabled=true;
        }
        StackPanel Prompt(string title, string description)
        {
            var content=new StackPanel { VerticalAlignment=VerticalAlignment.Center, MaxWidth=560 };
            content.Children.Add(Text(title,22)); content.Children.Add(Text(description,14));
            layout.IsEnabled=false; overlay.Child=content; Ui.Show(overlay,true);
            return content;
        }
        void Confirm(string title,string description,string label,Action accepted)
        {
            var content=Prompt(title,description);
            var buttons=new WrapPanel { Margin=new Thickness(0,14,0,0) }; content.Children.Add(buttons);
            var confirm=Button(label); confirm.Click+=(s,e)=> { DismissPrompt(); accepted(); }; buttons.Children.Add(confirm);
            var cancel=Button("Cancel"); cancel.Click+=(s,e)=>DismissPrompt(); buttons.Children.Add(cancel);
            cancel.Focus();
        }
        void Capture(int action,int slot)
        {
            var content=Prompt("Bind · "+GameSettings.Labels[action],"Choose a key or mouse button for binding "+(slot+1)+".");
            var prompt=Text("Press a key, or click / scroll inside the capture area.",14); content.Children.Add(prompt);
            var area=new Border { Name="BindingCaptureArea", Background=new SolidColorBrush(Color.FromRgb(11,20,32)), BorderBrush=Accent, BorderThickness=new Thickness(1), Height=90, Focusable=true, Child=new TextBlock { Text="Capture keyboard or mouse input", Foreground=Accent, HorizontalAlignment=HorizontalAlignment.Center, VerticalAlignment=VerticalAlignment.Center } }; content.Children.Add(area);
            Action<int> accept=key=> {
                if(!GameSettings.KeyAllowed(key)) { prompt.Text="That key is reserved by the game. Choose another."; return; }
                DismissPrompt();
                Action assign=()=> { model.Assign(action,slot,key,true); RefreshBindings(); bindingButtons[action,slot].Focus(); };
                int conflict=model.Conflict(action,key);
                if(conflict>=0) Confirm("Move binding?","This key is assigned to "+GameSettings.Labels[conflict]+". Move it to "+GameSettings.Labels[action]+"?","Move binding",assign);
                else assign();
            };
            Ui.Capture(area,accept,()=> { DismissPrompt(); bindingButtons[action,slot].Focus(); });
            var buttons=new WrapPanel { Margin=new Thickness(0,12,0,0) }; content.Children.Add(buttons);
            var escape=Button("Bind Escape"); escape.Click+=(s,e)=>accept(27); buttons.Children.Add(escape);
            var clear=Button("Clear binding"); clear.Click+=(s,e)=>accept(0); buttons.Children.Add(clear);
            var cancel=Button("Cancel"); cancel.Click+=(s,e)=> { DismissPrompt(); bindingButtons[action,slot].Focus(); }; buttons.Children.Add(cancel);
            Ui.FocusWhenReady(area);
        }
        void UpdatePerformanceAdvice()
        {
            if(vrr==null || scale==null) return;
            int w,h,n;
            bool original=Int32.TryParse(width.Text,out w) && Int32.TryParse(height.Text,out h) && w==0 && h==0;
            scale.IsEnabled=original;Ui.Show(consoleScalePanel,original);
            Int32.TryParse(Convert.ToString(scale.SelectedItem),out n);
            var notes=new System.Collections.Generic.List<string>();
            notes.Add(frameRate.SelectedIndex>0 ? "Native high-refresh target: "+GameSettings.NativeFrameRates[frameRate.SelectedIndex]+" FPS (Beta). Actual FPS depends on your game build, hardware and display." : "Original 60 FPS timing. Your desktop refresh rate stays unchanged.");
            if(original && n>1) notes.Add(n+"× console scale draws "+(n*n)+"× the scene pixels. Reduce it to 1 first if FPS drops.");
            else if(!original) notes.Add("The console scale is inactive at this output resolution.");
            else notes.Add("Console scale is already 1×.");
            int percent=new[]{100,125,150,200}[supersampling.SelectedIndex];
            notes.Add(percent==100?"Supersampling is off.":"Supersampling: "+percent+"% on each axis ("+((percent*percent)/10000.0).ToString("0.##",CultureInfo.InvariantCulture)+"× scene pixels). Reduce it if FPS drops. Internal targets are limited to 7680 × 4320; large modes use a lower scale.");
            notes.Add("Save and restart after changes.");
            performanceAdvice.Text=String.Join("\n\n",notes);
        }
        void Save()
        {
            if(!save.IsEnabled)return;
            try
            {
                double number; int w=0,h=0;
                Core.Require(Double.TryParse(sensitivity.Text,NumberStyles.Float,CultureInfo.InvariantCulture,out number),"Enter a numeric sensitivity, using a decimal point.");
                Core.Require(Int32.TryParse(width.Text,out w) && Int32.TryParse(height.Text,out h),"Enter a whole-number width and height (0 × 0 keeps the console resolution).");
                model.ChatTextSize=ChatValue(chatTextSize);model.ChatBackgroundOpacity=ChatValue(chatOpacity);model.ChatMessageDuration=ChatValue(chatDuration);
                model.Sensitivity=number; model.MouseEnabled=enabled.IsChecked==true; model.InvertY=invert.IsChecked==true;
                model.SetPlayerDevices(new[]{Devices[device.SelectedIndex]}.Concat(localDevices.Select(x=>Devices[x.SelectedIndex+1])).ToArray());
                model.VerticalFov=(int)Math.Round(fov.Value);
                model.CrosshairSize=(int)Math.Round(crosshairSize.Value);
                model.Width=w; model.Height=h; model.Fullscreen=fullscreen.IsChecked==true; model.Vrr=vrr.IsChecked==true; model.VSync=vsync.IsChecked==true; model.ShowCounter=fps.IsChecked==true;
                model.Msaa=new[]{1,2,4,8}[msaa.SelectedIndex];model.PostAntiAliasing=edgeSmoothing.SelectedIndex;
                model.Supersampling=supersampling.SelectedIndex;
                model.AmbientOcclusion=ambientOcclusion.IsChecked==true?1:0;model.ShaderCache=shaderCache.IsChecked==true;
                model.NativeFps=GameSettings.NativeFrameRates[frameRate.SelectedIndex];
                model.EnhancedTextures=enhancedTextures.IsChecked==true;
                model.EnhancedAudio=enhancedAudio.IsChecked==true;
                for(int i=0;i<audioVolumes.Length;i++)model.AudioVolumes[i]=(int)Math.Round(audioVolumes[i].Value);
                model.DialogueFocus=dialogueFocus.IsChecked==true;model.ImpactRange=impactRange.SelectedIndex;
                model.SpatialAudio=spatialAudio.IsChecked==true;model.ExtendedGunfire=extendedGunfire.IsChecked==true;
                model.EnvironmentalAudio=environmentalAudio.IsChecked==true;model.AmbientAudio=ambientAudio.IsChecked==true;
                model.LanguagePack=GameSettings.LanguagePacks[languagePack.SelectedIndex];
                model.Renderer=GameSettings.Renderers[renderer.SelectedIndex];
                model.SkipStartupSplashes=skipSplashes.IsChecked==true;
                model.MapMakerLimits=mapMakerLimits.IsChecked==true;model.MapMakerOverlap=mapMakerOverlap.IsChecked==true;model.MapMakerStackItems=mapMakerStackItems.IsChecked==true;
                var aliveLabel=Convert.ToString(mapMakerAlive.SelectedItem,CultureInfo.InvariantCulture);
                int alive=GameSettings.MapMakerAliveDefault;
                for(int n=GameSettings.MapMakerAliveMin;n<=GameSettings.MapMakerAliveMax;n++) if(GameSettings.MapMakerAliveLabel(n)==aliveLabel) alive=n;
                model.MapMakerAlive=alive;
                model.DeveloperToolsEnabled=developerTools.IsChecked==true;
                model.DiscordEnabled=discordEnabled.IsChecked==true;model.DiscordApplicationId=discordId.Text.Trim();
                model.Scale=Int32.Parse((string)scale.SelectedItem); model.Anisotropy=Int32.Parse((string)filtering.SelectedItem);
                model.Save();UpdateTextureDetails();savedDraft=Draft();RefreshSaveState();
                if(Saved!=null)Saved();
            }
            catch(Exception ex) { status.Foreground=Accent; status.Text=ex.Message; }
        }
    }
}
