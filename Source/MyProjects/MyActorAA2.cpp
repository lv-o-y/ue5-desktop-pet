// Fill out your copyright notice in the Description page of Project Settings.

#include "MyActorAA2.h"

#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#include "Windows/HideWindowsPlatformTypes.h"
#include "UObject/ConstructorHelpers.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SWindow.h"
#include "GameFramework/PlayerController.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"

#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"

static WNDPROC GOriginalWndProc = nullptr;
static POINT GDragStart = { 0, 0 };
static bool  GDragging = false;
static AMyActorAA2* GPet = nullptr;

// 判断屏幕坐标是否落在「标题栏区域」（顶部 40px + 四周 10px）
static bool IsTitleArea(HWND hwnd, int ScreenX, int ScreenY)
{
    RECT rc;
    GetWindowRect(hwnd, &rc);
    const int lx = ScreenX - rc.left;
    const int ly = ScreenY - rc.top;
    const int w  = rc.right - rc.left;
    const int h  = rc.bottom - rc.top;
    return (ly < 40 || lx < 10 || lx > w - 10 || ly > h - 10);
}

static LRESULT CALLBACK PetWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    //if (GEngine) {
    //    GEngine->AddOnScreenDebugMessage(2, 1.0f, FColor::White, FString::Printf(TEXT("收到消息 0x%04x"), msg));
    //}
    //
    //if (msg == WM_RBUTTONDOWN) {
    //    GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Cyan, TEXT("右键被点到了"));
    //    return 0;
    //}
    if (msg == WM_CAPTURECHANGED) {
        GDragging = false;
        return 0;
    }

    if (msg == WM_MOUSEWHEEL) {                           //滚轮缩放
        short delta = GET_WHEEL_DELTA_WPARAM(wParam);

        if (GPet && delta != 0) {
            FVector S = GPet->GetActorScale3D();
            const float k = (delta > 0) ? 1.15f : (1.0f / 1.15f);

            //S.X *= k;
            //S.X = FMath::Clamp(S.X, 0.3f, 5.0f);
            //S.Y = S.X;
            //S.Z = S.X;

            GPet->UserScale *= k;
            GPet->UserScale = FMath::Clamp(GPet->UserScale, 0.3f, 5.0f);

            //GPet->SetActorScale3D(S);
            //GPet->UserScale = S.X;
            GPet->ApplyScale();        //控制调用           
        }
        return 0;
    }

    // 自己实现拖动：不进 Windows 的模态循环，游戏不会卡
    if (msg == WM_LBUTTONDOWN)
    {
        POINT pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
        ClientToScreen(hwnd, &pt);
        if (IsTitleArea(hwnd, pt.x, pt.y))
        {
            GetCursorPos(&GDragStart);
            GDragging = true;
            SetCapture(hwnd);
            return 0;
        }
    }

    if (msg == WM_MOUSEMOVE && GDragging)
    {
        if ((wParam & MK_LBUTTON) == 0) {
            GDragging = false;
            ReleaseCapture();
            return 0;
        }
        POINT Cur;
        GetCursorPos(&Cur);
        RECT rc;
        GetWindowRect(hwnd, &rc);
        SetWindowPos(hwnd, nullptr,
            rc.left + (Cur.x - GDragStart.x),
            rc.top + (Cur.y - GDragStart.y),0, 0, SWP_NOSIZE | SWP_NOZORDER);
        GDragStart = Cur;
        return 0;
    }

    if (msg == WM_LBUTTONUP && GDragging)
    {
        GDragging = false;
        ReleaseCapture();
        return 0;
    }

    return CallWindowProc(GOriginalWndProc, hwnd, msg, wParam, lParam);
}

void AMyActorAA2::ApplyScale() {             //新增加比例控制。
    const float mult = (CurrentState == EPetState::Happy) ? 1.2f : 1.0f;
    //SetActorScale3D(FVector(UserScale * mult));  //放大整个vector
    Mesh->SetRelativeScale3D(FVector(UserScale * mult));
    Mesh->SetRelativeLocation(FVector(0.0f, 0.0f, ((UserScale * mult)/2)*100.0f+50.f));
}
// Sets default values
AMyActorAA2::AMyActorAA2()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	//Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	//RootComponent = Mesh;
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    RootComponent = SceneRoot;

    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    Mesh->SetupAttachment(SceneRoot);
    Mesh->SetRelativeLocation(FVector(0.0f , 0.0f ,100.0f ));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(
        TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (CubeAsset.Succeeded())
    {
        Mesh->SetStaticMesh(CubeAsset.Object);
    }
    if (CubeAsset.Succeeded()) {
        CubeMesh = CubeAsset.Object;    
        Mesh->SetStaticMesh(CubeMesh);
    }

    EyeLeft = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EyeLeft"));
    EyeLeft->SetupAttachment(Mesh);
    EyeLeft->SetRelativeLocation(FVector(20.0f , -42.0f , 20.0f));
    EyeLeft->SetRelativeScale3D(FVector(0.25f , 0.25f , 0.25f));

    EyeRight = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EyeRight"));
    EyeRight->SetupAttachment(Mesh);
    EyeRight->SetRelativeLocation(FVector(-20.0f, -42.0f, 20.0f));
    EyeRight->SetRelativeScale3D(FVector(0.25f, 0.25f, 0.25f));

    Tail = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Tail"));
    Tail->SetupAttachment(Mesh);
    Tail->SetRelativeRotation(FRotator(0.0f ,0.0f , 90.0f));
    Tail->SetRelativeLocation(FVector(0.0f , 62.5f , -20.0f));
    Tail->SetRelativeScale3D(FVector(0.25f, 0.25f, 0.25f));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(
        TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (SphereAsset.Succeeded()) {
        EyeLeft->SetStaticMesh(SphereAsset.Object);
        EyeRight->SetStaticMesh(SphereAsset.Object);
    }
    if (SphereAsset.Succeeded()) {
        SphereMesh = SphereAsset.Object;
    }

	// 编辑器默认的网格材质（WorldGridMaterial）没有 Color 参数，
	// 换成 BasicShapeMaterial 才能用 SetVectorParameterValue 改色
	static ConstructorHelpers::FObjectFinder<UMaterial> MatAsset(
		TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (MatAsset.Succeeded())
	{
		Mesh->SetMaterial(0, MatAsset.Object);
        EyeLeft->SetMaterial(0, MatAsset.Object);
        EyeRight->SetMaterial(0, MatAsset.Object);
        Tail->SetMaterial(0,MatAsset.Object);
	}

    static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeAsset(
        TEXT("/Engine/BasicShapes/Cone.Cone"));
    if (ConeAsset.Succeeded()) {
        Tail->SetStaticMesh(ConeAsset.Object);
    }

    static ConstructorHelpers::FClassFinder<UUserWidget> MenuBP(TEXT("/Game/WBP_PetMenu"));
    if (MenuBP.Succeeded()) { MenuWidgetClass = MenuBP.Class; }

}

// Called when the game starts or when spawned
void AMyActorAA2::BeginPlay()
{
    Super::BeginPlay();           //新 唉又是这个Super是运行父类的模板？有些忘记了，但好像是保证数据同步？

    // 站到摄像机正前方 300 单位，保证一开始就在画面里
    if (APlayerController* PC = GetWorld()->GetFirstPlayerController())//新 不了解这些类型的意义，还有函数的使用原理
    {
        FVector CamLoc;
        FRotator CamRot;  // 新  我查了这2个类型为了获取对象的这2个参数值1个是坐标，1个是旋转？
        PC->GetPlayerViewPoint(CamLoc, CamRot);
        SetActorLocation(CamLoc + CamRot.Vector() * 300.0f); //新 有些不理解。
    }

    if (!GEngine || !GEngine->GameViewport) return;//新 GEngine 作为整个引擎的指针？能获取所有的信息？

    TSharedPtr<SWindow> Window = GEngine->GameViewport->GetWindow();
    if (!Window.IsValid()) return;

    TSharedPtr<FGenericWindow> NativeWindow = Window->GetNativeWindow();
    if (!NativeWindow.IsValid()) return;

    HWND hwnd = static_cast<HWND>(NativeWindow->GetOSWindowHandle());
    if (!hwnd) return;           //新 这三行，我好像记得是为了拿到窗口句柄的。逐层判断好检测。但是不理解具体的获取原理，还有对这些类型 函数意义不了解

    GPet = this;        //新建      //新 这个我标注过，好像是拿到这个对象的属性this指针？给外部函数用的

    SetWindowTextW(hwnd, TEXT("Desktop Pet v0.3")); //新 这个看函数名可以知道是该窗口名字的，但是这些都有同一个问题，不知道操作原理

    LONG_PTR style = GetWindowLongPtr(hwnd, GWL_STYLE);
    style &= ~(WS_CAPTION | WS_THICKFRAME | WS_SYSMENU |WS_MINIMIZEBOX | WS_MAXIMIZEBOX); //新 这个好像是之前做的一个开关，不过嘛不知道是怎么操作的了，还有关的是什么
    style |= WS_POPUP;  // 新 这个是直接关掉？
    SetWindowLongPtr(hwnd, GWL_STYLE, style);
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
                                   //新 感觉这些窗口类的操作原理都不说特别明白，还有就是这些代码的意思不清楚。
    // --- D4a: 置顶 ---
    const int W = 600, H = 400;
    const int X = (GetSystemMetrics(SM_CXSCREEN) - W) / 2;
    const int Y = (GetSystemMetrics(SM_CYSCREEN) - H) / 2;
    SetWindowPos(hwnd, HWND_TOPMOST, X, Y, W, H, SWP_NOACTIVATE);// 新  有些不知道这里是在做什么的了

    // --- D4b: 整体半透明 ---
    LONG_PTR exStyle = GetWindowLongPtr(hwnd, GWL_EXSTYLE);
    exStyle |= WS_EX_LAYERED;
    SetWindowLongPtr(hwnd, GWL_EXSTYLE, exStyle);
    SetLayeredWindowAttributes(hwnd, 0, 220, LWA_ALPHA);// 新 这个看了一会也不是特别明白。总之这些东西现在感觉都还没理解这些类型，还有函数的操作方法，和意义

    GOriginalWndProc = (WNDPROC)SetWindowLongPtr(hwnd, GWLP_WNDPROC, (LONG_PTR)PetWndProc);//新 唉，这个是修改完后的应用操作嘛？看不会

    // 桌宠不抓鼠标：显示光标，不锁定视口
    if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
    {
        PC->bShowMouseCursor = true;

        FInputModeGameAndUI InputMode;
        InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        InputMode.SetHideCursorDuringCapture(false);
        PC->SetInputMode(InputMode);

        PC->ClickEventKeys.AddUnique(EKeys::RightMouseButton);
        // 让 Actor 能收到鼠标点击
        PC->bEnableClickEvents = true;
        PC->bEnableMouseOverEvents = true;     //新 这些也是类型内部的设置操作。看的也不明白，同样也不理解底层原理
    }

    // --- Week 3: 动态材质实例 ---
    if (Mesh)  //新 判断立方体是否生成？     //新 这后面的就和窗口没关系啦~
    {
        DynMat = Mesh->CreateDynamicMaterialInstance(0);  // 新  这个函数来创建动态实例标记为0号,再把指针赋值给DunMat。唉现在看来，为什么要给DynMat呢，就是为了用另一个容器来装？
        //if (DynMat)
        //{
        //    // 把所有 Vector 参数名打到屏幕上，确认该用哪个再写死      //新  这些是你带我写的调试代码，底层也是不清楚。
        //    TArray<FMaterialParameterInfo> Infos;
        //    TArray<FGuid> Guids;
        //    DynMat->GetAllVectorParameterInfo(Infos, Guids);
        //    for (const FMaterialParameterInfo& Info : Infos)
        //    {
        //        if (GEngine)
        //        {
        //            GEngine->AddOnScreenDebugMessage(-1, 20.f, FColor::Yellow,
        //                FString::Printf(TEXT("MatParam: %s"), *Info.Name.ToString()));
        //        }
        //    }
        //}
    }
    if (EyeLeft) {// 左眼的材质副本：改它不影响立方体和右眼      //新 相同的操作，但这是为了设置子类眼睛的参数。
        DynMatEL = EyeLeft->CreateDynamicMaterialInstance(0);  // 新 这里也是要用新容器来装，我又想了一想指针，难道是因为EyeLeft原本指向的是这个眼睛模型的内存？为了不修改这个指针才建立的新容器？用新容器指针来修改原模型材质？
        DynMatEL->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.0f, 0.0f, 0.0f));
    }
    if (EyeRight) {
        DynMatER = EyeRight->CreateDynamicMaterialInstance(0);
        DynMatER->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.0f, 0.0f, 0.0f));
    }
}

// 被鼠标点击时调用
void AMyActorAA2::NotifyActorOnClicked(FKey ButtonPressed)
{
	Super::NotifyActorOnClicked(ButtonPressed);

    if (ButtonPressed == EKeys::RightMouseButton) {
        if (!IsValid(PetMenu) || !PetMenu->IsInViewport()) {
            PetMenu = CreateWidget<UUserWidget>(GetWorld(), MenuWidgetClass);
            if (PetMenu) PetMenu->AddToViewport();
        }
        return;
    }

	CurrentState = EPetState::Happy;
    EyeLeft->SetRelativeScale3D(FVector(0.25f, 0.25f, 0.25f));
    EyeRight->SetRelativeScale3D(FVector(0.25f, 0.25f, 0.25f));
	StateTimer = 0.0f;
    NoOneCaresTimer = 0.0f;

    float Now = GetWorld()->GetTimeSeconds();       // 双击换形态
    if (Now - LastClickTime < 0.3f) {
        bIsCube = !bIsCube;
        Mesh->SetStaticMesh(bIsCube ? CubeMesh : SphereMesh);
        DynMat = Mesh->CreateDynamicMaterialInstance(0);
    }
    LastClickTime = Now;
	//SetActorScale3D(FVector(UserScale * 1.2f));   // 变胖一点      //二次修改为对实时大小变大。
    ApplyScale();

	// Week 3: 被戳了就变色
	if (DynMat) {
		DynMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.2f, 1.0f, 0.3f));
	}
    if (ClickMush) {
        UGameplayStatics::PlaySound2D(this,ClickMush);
    }
    if (ClickFX) {
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, ClickFX, Mesh->GetComponentLocation());
    }

}

// Called every frame
void AMyActorAA2::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);         //新：有些忘记这个了

    //if (GEngine) {                           //拿来获取坐标的
    //    FVector Now = GetActorLocation();
    //    GEngine->AddOnScreenDebugMessage(
    //        1,
    //        0.0f,
    //        FColor::Yellow,
    //        FString::Printf(TEXT("state=%d Y=%0.1f Dir=%.0f"), (int)CurrentState,Now.Y, MoveDirection)
    //    );
    //}
    
	// ① 一直转（Happy 时转更快）    //新 通过识别状态改变转速参数
	const float SpeedMul = (CurrentState == EPetState::Happy) ? 5.0f : 1.0f;        //旋转已被关闭
	FRotator NewRotation = GetActorRotation();      // 新  应该是拿到这个对象的转速的，唉这在内存里面是怎么操作的呢？
	//NewRotation.Yaw += RotateSpeed * SpeedMul * DeltaTime;
    NewRotation.Yaw += (CurrentState == EPetState::Sleeping) ?  0.0f : RotateSpeed * SpeedMul * DeltaTime;  //新  这是看看是不说睡着了，然后给值
	SetActorRotation(NewRotation);

	// ② 状态计时
	StateTimer += DeltaTime;
    NoOneCaresTimer += DeltaTime;       //二个会递增的数

    if (CurrentState == EPetState::Sleeping && NoOneCaresTimer > SleepTime) { //新 这好像是一个随机惊醒的函数
        CurrentState = EPetState::Idle;
        EyeLeft->SetRelativeScale3D(FVector(0.25f, 0.25f, 0.25f));
        EyeRight->SetRelativeScale3D(FVector(0.25f, 0.25f, 0.25f));
        SleepTime = 0.0f;
        StateTimer = 0.0f;
        NoOneCaresTimer = 0.0f;
        if (DynMat)
        {
            DynMat->SetVectorParameterValue(TEXT("Color"), FLinearColor::White);
        }
    }

	// ③ 状态切换
	if (CurrentState == EPetState::Idle && StateTimer > 2.0f)  //新 停下的时间一过就走路
	{
		CurrentState = EPetState::Walking;
        if (DynMat)
        {
            DynMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.0f, 0.0f, 0.25f));
        }
		StateTimer = 0.0f;
	}
	else if (CurrentState == EPetState::Walking && StateTimer > 3.0f) //新 走动的时间一过就 待机
	{
		CurrentState = EPetState::Idle;
		StateTimer = 0.0f;
        if (DynMat)
        {
            DynMat->SetVectorParameterValue(TEXT("Color"), FLinearColor::White);
        }
	}
	else if (CurrentState == EPetState::Happy && StateTimer > 2.0f)  //新 被点击时 快乐的时间一过就待机
	{
		CurrentState = EPetState::Idle;
		StateTimer = 0.0f;
		//SetActorScale3D(FVector(UserScale));   // 恢复原来的大小
        ApplyScale();

		// Week 3: 颜色也恢复
		if (DynMat)
		{
			DynMat->SetVectorParameterValue(TEXT("Color"), FLinearColor::White);
		}
	}

	// ④ 走动时移动位置
	if (CurrentState == EPetState::Walking) // 新 在走动时没帧更改对象的位置。
	{
		FVector Loc = GetActorLocation(); // 新 获取这个对象的坐标
		Loc.Y += MoveSpeed * MoveDirection * DeltaTime;

		if (Loc.Y > Boundaries) MoveDirection = -1.0f;  //新 根据移动的位移 来控制方向
		if (Loc.Y < -Boundaries) MoveDirection = 1.0f;

		SetActorLocation(Loc);
	}

    if (CurrentState != EPetState::Sleeping)
    {
        BlinkIntervalTimer += DeltaTime; //新 眨眼的计时器 
        if (BlinkTimer > 0.0f) { 
            BlinkTimer += DeltaTime;
            if (BlinkTimer > 0.15f) {//新 眨眼时的时间一过就还原
                BlinkTimer = 0.0f;
                EyeLeft->SetRelativeScale3D(FVector(0.25f, 0.25f, 0.25f));
                EyeRight->SetRelativeScale3D(FVector(0.25f, 0.25f, 0.25f));
            }
        }
        else if(BlinkIntervalTimer > 3.0f){ //新 眨眼间隔时间一到就眨眼，并给眨眼时间增值，使还原操作能进行。
            BlinkIntervalTimer = 0.0f;
            BlinkTimer = 0.01f;
            EyeLeft->SetRelativeScale3D(FVector(0.25f, 0.25f, 0.02f));
            EyeRight->SetRelativeScale3D(FVector(0.25f, 0.25f, 0.02f));
        }

        float t = GetWorld()->GetTimeSeconds();
        float swing = FMath::Sin(t*3.0f)*10.0f;
        Tail->SetRelativeRotation(FRotator(0.0f , 0.0f , 90.0f+swing));

    }

    if (NoOneCaresTimer > 15.0f) {     //新  时间一到就睡觉
        //float LevelOfAlertness = FMath::RandRange(5.0f, 15.0f);
        //if (LevelOfAlertness > 12.0f) {
        //    CurrentState = EPetState::Idle;
        //}
        CurrentState = EPetState::Sleeping;
        EyeLeft->SetRelativeScale3D(FVector(0.25f, 0.25f, 0.02f));
        EyeRight->SetRelativeScale3D(FVector(0.25f, 0.25f, 0.02f));
        NoOneCaresTimer = 0.0f;
        SleepTime = FMath::RandRange(5.0f, 15.0f);  //新 这个随机数和上面的函数有联动
        BlinkTimer = 0.0f;
        BlinkIntervalTimer = 0.0f;
        if (Tail) Tail->SetRelativeRotation(FRotator(0.0f, 0.0f, 90.0f));
        if (DynMat) {
            DynMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.0f, 0.0f, 0.5f));
        }
    }
}
