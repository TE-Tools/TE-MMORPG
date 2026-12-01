// Fenster-Symbol und Titel (Thomas, 01.12.: „in der Symbolleiste kommt immer nur das U und nicht das Portalis-Logo“).
// Solange das Spiel über UnrealEditor.exe -game startet, zeigt Windows das Unreal-Symbol der .exe. Hier setzt das Spiel
// beim Start sein Fenster auf game/Build/Windows/Application.ico (tools/assets/icon_zeichnen.py) und den Titel
// „Portalis – Way of Elements“ (E64). Mit der späteren Spiel-.exe (Launcher, E60) ist das Symbol schon in der .exe.
#include "PortalisWindowIcon.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/Paths.h"
#include "PortalisLog.h"
#include "Widgets/SWindow.h"

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

bool UPortalisWindowIconSubsystem::bDone = false;

bool UPortalisWindowIconSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UPortalisWindowIconSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bDone)
	{
		return;
	}
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	TSharedPtr<SWindow> Window = Viewport ? Viewport->GetWindow() : nullptr;
	if (!Window.IsValid() || !Window->GetNativeWindow().IsValid())
	{
		return;
	}
	bDone = true;
	Window->SetTitle(NSLOCTEXT("PortalisWindowIcon", "Titel", "Portalis – Way of Elements"));
#if PLATFORM_WINDOWS
	const FString Ico = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Build/Windows/Application.ico"));
	HWND Hwnd = static_cast<HWND>(Window->GetNativeWindow()->GetOSWindowHandle());
	if (Hwnd && FPaths::FileExists(Ico))
	{
		// Großes Symbol (Taskleiste, Alt+Tab) und kleines (Titelleiste) aus derselben .ico-Datei
		HICON Big = static_cast<HICON>(LoadImageW(nullptr, *Ico, IMAGE_ICON, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_LOADFROMFILE));
		HICON Small = static_cast<HICON>(LoadImageW(nullptr, *Ico, IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_LOADFROMFILE));
		if (Big) { SendMessageW(Hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(Big)); }
		if (Small) { SendMessageW(Hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(Small)); }
		UE_LOG(LogPortalis, Display, TEXT("[Fenster] Portalis-Symbol gesetzt (%s)"), Big ? TEXT("ok") : TEXT("Datei nicht lesbar"));
	}
#endif
}
