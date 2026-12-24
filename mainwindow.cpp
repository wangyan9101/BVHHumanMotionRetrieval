#include "mainwindow.h"
#include <QApplication>
#include <QScreen>
#include <QSignalBlocker>
#include <QDir>
#include <QFileInfo>
#include <QMessageBox>
#include "MyGraphWidget.h"
#include "QSketchPadTest.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    //���ھ���
    if (auto screen = QGuiApplication::primaryScreen())
        move(screen->availableGeometry().topLeft());


    const QDir executableDir(QCoreApplication::applicationDirPath());
    _AssetDirectory = executableDir.filePath("assets");
    // Also support an existing development build before assets are deployed.
    if (!QFileInfo::exists(QDir(_AssetDirectory).filePath(DATA_BASE_FILE)))
        _AssetDirectory = executableDir.absoluteFilePath("../../assets");

    _SetupUI();
    setWindowTitle("Qt Human Motion Retrieval");

    /*ƥ�����㷨 @wy */
    _SetupSearch();

}

MainWindow::~MainWindow()
{
}

VOID MainWindow::mousePressEvent(QMouseEvent * event)
{

}

VOID MainWindow::paintEvent(QPaintEvent * event)
{
}


VOID MainWindow::_SetupUI(void)
{
    _FileMenu = menuBar()->addMenu(tr("File(&F)"));
    _FileMenu->addAction(tr("Quit(&Q)"));

    //_pSketchPad = new QSketchPad(this);
    //_pSketchPad->setGeometry(440, 30, 400, 640);

    //MyGraphWidget *myGraphWidget = new MyGraphWidget(this);
    //myGraphWidget->setGeometry(440, 30, 400, 640);
    _pSketchPadTest = new QSketchPadTest(this);
    _pSketchPadTest->setGeometry(440, 30, 400, 640);
    //_pGraphWidget = new GraphWidget(this);
    //_pGraphWidget->setGeometry(440, 30, 400, 640);

    _pBVHPlayer = new QBVHPlayer(QRect(860, 30, 400, 540), this, 0.40f, 0.25f);
    _pBVHPlayer->Renderer().Camera().SetAspect(400.0f / 600.0f);
    _pBVHPlayer->Renderer().SetBackGroundColor(D3DXCOLOR(0.6f, 0.6f, 1.0f, 1.0f));
    _pSlider = new QSlider(Horizontal, this);
    _pSlider->setGeometry(860, 575, 400, 20);
    _pPlayButton = new QPushButton(tr("Play"), this);
    _pPlayButton->setGeometry(1020, 610, 80, 30);
    _pPauseButton = new QPushButton(tr("Pause"), this);
    _pPauseButton->setGeometry(920, 610, 80, 30);
    _pStopButton = new QPushButton(tr("Stop"), this);
    _pStopButton->setGeometry(1120, 610, 80, 30);

    for (UINT y = 0; y < 3; ++y){
        for (UINT x = 0; x < 2; ++x){
            QSketchPad * pDisplayPad = new QSketchPad(this);
            pDisplayPad->setGeometry(20 + 205 * x, 30 + 215 * y, 195, 210);
            pDisplayPad->SetDrawable(FALSE);
            pDisplayPad->SetId(y*2+x);
            _DisplayPads.push_back(pDisplayPad);
        }
    }

    //ʵ�� QComboBox
    _pComboBox = new QComboBox(this) ;
    //�ؼ���ʾλ�ô�С
    _pComboBox->setGeometry(QRect(440, 30, 125, 25)) ;
    //�����ַ����б�
    QStringList str;
    str << "NULL" << "walk" << "run" << "jump" << "dance" << "basketball" << "soccer" << "drink" << "climb"
        << "bend" << "GRSbasketball" << "swim" << "putclothes" << "step" << "sit" << "skids" << "DiffcultMovement"
        << "Hand" << "Leg" << "Other" << "Social";
    //���ַ����б����� QComboBox �ؼ�
    _pComboBox->addItems(str) ;

    //ʵ�� QComboBox
    _pComboBoxLimb = new QComboBox(this) ;
    //�ؼ���ʾλ�ô�С
    _pComboBoxLimb->setGeometry(QRect(715, 30, 125, 25)) ;
    //�����ַ����б�
    QStringList str1;
    str1 << "Null" << "Body" << "RArm" << "LArm" << "RLeg" << "LLeg";
    //���ַ����б����� QComboBox �ؼ�
    _pComboBoxLimb->addItems(str1) ;



    setFixedSize(1280, 680);

    connect(_pBVHPlayer, SIGNAL(DataLoaded(int, int)), _pSlider, SLOT(setRange(int, int)));
    connect(_pSlider, SIGNAL(valueChanged(int)), _pBVHPlayer, SLOT(GotoFrame(int)));
    connect(_pBVHPlayer, &QBVHPlayer::FramePlayed, this, [this](int frame) {
        const QSignalBlocker blocker(_pSlider);
        _pSlider->setValue(frame);
    });
    connect(_pPlayButton, &QPushButton::clicked, this, [this] { _pBVHPlayer->Play(); });
    connect(_pPauseButton, SIGNAL(clicked()), _pBVHPlayer, SLOT(Pause()));
    connect(_pStopButton, SIGNAL(clicked()), _pBVHPlayer, SLOT(Stop()));

    _pBVHPlayer->Load(QDir(_AssetDirectory).filePath("1754.bvh").toStdString(), 0.2f);
}

/*ƥ�����㷨 @wy */
void MainWindow::_SetupSearch(void)
{
    _pSketchSearch = new QSketchSearch();
    const QString databasePath = QDir(_AssetDirectory).filePath(DATA_BASE_FILE);
    if (!_pSketchSearch->ReadDataBase(databasePath.toStdString())) {
        QMessageBox::warning(this, tr("Motion database unavailable"),
            tr("Cannot load motion database:\n%1\nPlease restore the assets folder next to the executable.")
                .arg(QDir::toNativeSeparators(databasePath)));
    }
    // 	connect(_pSketchPad, SIGNAL(StrokeAdded()), this, SLOT(AddStroke()));
    // 	connect(_pSketchPad, SIGNAL(RightButtonClicked()), _pSketchPad, SLOT(Clear()));

    connect(_pSketchPadTest, SIGNAL(StrokeAdded()), this, SLOT(AddStroke()));
    connect(_pSketchPadTest, SIGNAL(RightButtonClicked()), _pSketchPadTest, SLOT(Clear()));
    connect(_pSketchPadTest, SIGNAL(AdjustedSkeleton()), this, SLOT(AjustSkeleton()));
    for (int i = 0; i < _DisplayPads.size(); i++){
        connect(_DisplayPads[i], SIGNAL(LeftButtonClicked(int)), this, SLOT(PreviewPad(int)));
    }
    connect(_pComboBox, SIGNAL(currentIndexChanged(int)), this, SLOT(ChangeKeyWord()));
    connect(_pComboBoxLimb, SIGNAL(currentIndexChanged(int)), this, SLOT(ChangeMainLimb()));
    _LastPadId = 0;
}

void MainWindow::AddStroke()
{
    ofstream OutBvhData("./OutBvhDataMainWindow.txt");
    //��������
    OutBvhData.close();

    Stroke tempStroke;
    vector<QPointF> tempNodesPos;
    //_pSketchPad->GetLastStroke(tempStroke);
    if (!_pSketchPadTest->GetLastStroke(tempStroke))
        return;

    //���ӱʻ�����
    _pSketchSearch->AddStroke(tempStroke);

    //��ʾ�ؽڵ�
    if (tempStroke.StrokeOrder < 5)
    {
        tempNodesPos=_pSketchSearch->GetTempNodes();
        _pSketchPadTest->AddNode(tempNodesPos);
    }


    //��ʾ��������
    vector<vector<QPainterPath>> ResKeyFramesPaths;//����·��
    _pSketchSearch->GetResPath(ResKeyFramesPaths);
    UINT N=0;
    for (int i = 0; i < 6; i++){
        _DisplayPads[i]->Clear();
        _DisplayPads[i]->SetDrawable(false);
        if (static_cast<size_t>(i) < ResKeyFramesPaths.size()) {
            const auto &paths = ResKeyFramesPaths[i];
            for (UINT j = 0; j < paths.size() && j < 5; ++j)
                _DisplayPads[i]->AddStroke(paths[j], j);
        }
        _DisplayPads[i]->update();
    }

    _DisplayPads[_LastPadId]->SetStrokeColor(black);
}

void MainWindow::PreviewPad(int idpad)
{
    string FileName;
    int FrameIndex = 0;
    float ViewAngle = 0;
    if (idpad < 0 || static_cast<size_t>(idpad) >= _DisplayPads.size() ||
        !_pSketchSearch->GetFile(idpad, FileName, FrameIndex, ViewAngle))
        return;

    ofstream OutBvhData("./OutBvhDataMainWindowPreviewPad.txt");
    //��������
    OutBvhData<<"idPad:"<<idpad<<endl;
    //OutBvhData.close();

    _DisplayPads[_LastPadId]->SetStrokeColor(black);
    _DisplayPads[_LastPadId]->update();

    _DisplayPads[idpad]->SetStrokeColor(red);
    _DisplayPads[idpad]->update();
    _LastPadId = idpad;


    //���������ߡ��ܲ�������-�ſ�����������
    OutBvhData<<"FileName:"<<FileName<<endl;
    OutBvhData<<"FrameIndex:"<<FrameIndex<<endl;
    OutBvhData<<"ViewAngle:"<<ViewAngle<<endl;
    const QString motionPath = QDir(_AssetDirectory).filePath(QString::fromStdString(FileName));
    if (!_pBVHPlayer->Load(motionPath.toStdString(), 1.0f)) {
        QMessageBox::warning(this, tr("Motion unavailable"),
            tr("Cannot load motion file:\n%1").arg(QDir::toNativeSeparators(motionPath)));
        return;
    }

    _pBVHPlayer->Renderer().Camera().ResetView();
    //ViewAngle+=90;

    _pBVHPlayer->Renderer().Camera().RotateOnHorizontal(-ViewAngle* D3DX_PI/ 180.0f );

    //_pBVHPlayer->Load("BVH1/02_04jump, balance.bvh", 1.0f);
    _pBVHPlayer->GotoFrame(FrameIndex);


    OutBvhData.close();
}

void MainWindow::AjustSkeleton()
{
    ofstream OutBvhData("./OutBvhDataMainWindowAjust.txt");
    //��������
    OutBvhData.close();


    vector<QPointF> uesrSkeletonNodesPos;
    _pSketchPadTest->GetSkeletonNodesPos(uesrSkeletonNodesPos);

    //�����Ǽ�����
    _pSketchSearch->SkeletonNodesPosToKeyFrame(uesrSkeletonNodesPos);

    //��ʾ��������
    vector<vector<QPainterPath>> ResKeyFramesPaths;//����·��
    _pSketchSearch->GetResPath(ResKeyFramesPaths);
    UINT N=0;
    for (int i = 0; i < 6; i++){
        _DisplayPads[i]->Clear();
        _DisplayPads[i]->SetDrawable(false);
        if (static_cast<size_t>(i) < ResKeyFramesPaths.size()) {
            const auto &paths = ResKeyFramesPaths[i];
            for (UINT j = 0; j < paths.size() && j < 5; ++j)
                _DisplayPads[i]->AddStroke(paths[j], j);
        }
        _DisplayPads[i]->update();
    }

    _DisplayPads[_LastPadId]->SetStrokeColor(black);
}

void MainWindow::ChangeKeyWord(){

    //���¹ؼ���
    _pSketchSearch->SetStyle(_pComboBox->currentText().toStdString());
    Stroke tempStroke;
    if (!_pSketchPadTest->GetLastStroke(tempStroke))
        return;
    //_pSketchSearch->AddStroke(tempStroke);
    _pSketchSearch->UpdateKeyWord(tempStroke.StrokeOrder);


    //��ʾ��������
    vector<vector<QPainterPath>> ResKeyFramesPaths;//����·��
    _pSketchSearch->GetResPath(ResKeyFramesPaths);
    UINT N=0;
    for (int i = 0; i < 6; i++){
        _DisplayPads[i]->Clear();
        _DisplayPads[i]->SetDrawable(false);
        if (static_cast<size_t>(i) < ResKeyFramesPaths.size()) {
            const auto &paths = ResKeyFramesPaths[i];
            for (UINT j = 0; j < paths.size() && j < 5; ++j)
                _DisplayPads[i]->AddStroke(paths[j], j);
        }
        _DisplayPads[i]->update();
    }

    _DisplayPads[_LastPadId]->SetStrokeColor(black);
}

void MainWindow::ChangeMainLimb()
{
    //���¹ؼ���
    int LimbNum = _pComboBoxLimb->currentIndex()-1;
    _pSketchSearch->SetLimb(_pComboBoxLimb->currentIndex());
    Stroke tempStroke;
    if (!_pSketchPadTest->GetLastStroke(tempStroke))
        return;
    //_pSketchSearch->AddStroke(tempStroke);
    _pSketchSearch->LimbSearch(tempStroke.StrokeOrder);


    //��ʾ��������
    _pSketchPadTest->SetMainLimb(LimbNum);

    vector<vector<QPainterPath>> ResKeyFramesPaths;//����·��
    _pSketchSearch->GetResPath(ResKeyFramesPaths);
    UINT N=0;
    for (int i = 0; i < 6; i++){
        _DisplayPads[i]->Clear();
        _DisplayPads[i]->SetDrawable(false);
        _DisplayPads[i]->SetMainLimb(LimbNum);
        if (static_cast<size_t>(i) < ResKeyFramesPaths.size()) {
            const auto &paths = ResKeyFramesPaths[i];
            for (UINT j = 0; j < paths.size() && j < 5; ++j)
                _DisplayPads[i]->AddStroke(paths[j], j);
        }
        _DisplayPads[i]->update();
    }

    _DisplayPads[_LastPadId]->SetStrokeColor(black);
}
