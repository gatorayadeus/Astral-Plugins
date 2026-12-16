; Instalador de Astral Audio (VST3): BACKVERB, STUTTERVOX, CHOIRDROP, VO-MIX, TOLO y ECLIPSE
[Setup]
AppId={{B7C1F2A4-5D3E-4A7B-9C21-6E0F8A1D3C55}
AppName=Astral Audio Plugins
AppVersion=1.0.0
AppPublisher=Astral Audio
DefaultDirName={commoncf64}\VST3
DisableProgramGroupPage=yes
DirExistsWarning=no
UsePreviousAppDir=no
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=Output
OutputBaseFilename=Instalador_Astral_Audio
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
WizardSizePercent=130,130
WizardImageFile=..\previews\banner.bmp
WizardSmallImageFile=..\previews\icon.bmp
UninstallDisplayName=Astral Audio Plugins (VST3)

[Languages]
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"

[Messages]
WelcomeLabel1=Bienvenido a Astral Audio
WelcomeLabel2=Este asistente instalara tus plugins VST3 en la carpeta de plugins de Windows.%n%nVeras las interfaces de todos los plugins y podras elegir cuales instalar.

[Types]
Name: "full"; Description: "Instalacion completa (los 6 plugins)"
Name: "custom"; Description: "Personalizada"; Flags: iscustom

[Components]
Name: "backverb";   Description: "BACKVERB - Reverb invertida de la primera silaba";                  Types: full custom
Name: "stuttervox"; Description: "STUTTERVOX - Tartamudeo de la primera silaba";           Types: full custom
Name: "choirdrop";  Description: "CHOIRDROP - Canticos de estadio y multitud";      Types: full custom
Name: "vomix";      Description: "VO-MIX - Asistente de mezcla vocal";           Types: full custom
Name: "tolo";       Description: "TOLO - Tololoche (instrumento)";               Types: full custom
Name: "eclipse";    Description: "ECLIPSE - Casete, cinta y vinilo lo-fi";               Types: full custom

[Files]
Source: "..\build\BackVerb_artefacts\Release\VST3\BACKVERB.vst3\*";     DestDir: "{app}\BACKVERB.vst3";   Components: backverb;   Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\build\StutterVox_artefacts\Release\VST3\STUTTERVOX.vst3\*"; DestDir: "{app}\STUTTERVOX.vst3"; Components: stuttervox; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\build\ChoirDrop_artefacts\Release\VST3\CHOIRDROP.vst3\*";   DestDir: "{app}\CHOIRDROP.vst3";  Components: choirdrop;  Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\build\VoMix_artefacts\Release\VST3\VO-MIX.vst3\*";          DestDir: "{app}\VO-MIX.vst3";     Components: vomix;      Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\build\Tolo_artefacts\Release\VST3\TOLO.vst3\*";             DestDir: "{app}\TOLO.vst3";       Components: tolo;       Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\build\Eclipse_artefacts\Release\VST3\ECLIPSE.vst3\*";       DestDir: "{app}\ECLIPSE.vst3";    Components: eclipse;    Flags: ignoreversion recursesubdirs createallsubdirs

; Imagenes de vista previa (solo se usan durante la instalacion)
Source: "..\previews\*.bmp"; DestDir: "{tmp}"; Flags: dontcopy

[Code]
var
  PreviewPage: TWizardPage;

procedure AddThumb(Page: TWizardPage; FileName, Caption: String; X, Y, W, H: Integer);
var
  Img: TBitmapImage;
  Lbl: TNewStaticText;
begin
  ExtractTemporaryFile(FileName);

  Img := TBitmapImage.Create(Page);
  Img.Parent := Page.Surface;
  Img.Left := X;
  Img.Top := Y;
  Img.Width := W;
  Img.Height := H;
  Img.Stretch := True;
  Img.Bitmap.LoadFromFile(ExpandConstant('{tmp}\' + FileName));

  Lbl := TNewStaticText.Create(Page);
  Lbl.Parent := Page.Surface;
  Lbl.Left := X;
  Lbl.Top := Y + H + ScaleY(2);
  Lbl.Caption := Caption;
  Lbl.Font.Style := [fsBold];
end;

procedure InitializeWizard;
var
  SW, SH, Gap, W, H, H2, X0, LblH: Integer;
begin
  PreviewPage := CreateCustomPage(wpWelcome, 'Tus plugins', 'Asi se ven las interfaces de Astral Audio');

  SW := PreviewPage.SurfaceWidth;
  SH := PreviewPage.SurfaceHeight;
  Gap := ScaleX(8);
  LblH := ScaleY(18);

  W := (SW - 2 * Gap) div 3;
  H := W * 528 div 840;
  H2 := (SH - 2 * LblH - Gap) div 2;
  if H > H2 then
  begin
    H := H2;
    W := H * 840 div 528;
  end;
  X0 := (SW - (3 * W + 2 * Gap)) div 2;

  AddThumb(PreviewPage, 'BACKVERB.bmp',   'BACKVERB',   X0,                 0,                 W, H);
  AddThumb(PreviewPage, 'STUTTERVOX.bmp', 'STUTTERVOX', X0 + W + Gap,       0,                 W, H);
  AddThumb(PreviewPage, 'CHOIRDROP.bmp',  'CHOIRDROP',  X0 + 2 * (W + Gap), 0,                 W, H);
  AddThumb(PreviewPage, 'VOMIX.bmp',      'VO-MIX',     X0,                 H + LblH + Gap,    W, H);
  AddThumb(PreviewPage, 'TOLO.bmp',       'TOLO',       X0 + W + Gap,       H + LblH + Gap,    W, H);
  AddThumb(PreviewPage, 'ECLIPSE.bmp',    'ECLIPSE',    X0 + 2 * (W + Gap), H + LblH + Gap,    W, H);
end;
