#pragma once
#include <QMainWindow>
#include <QMenuBar>
#include <QSlider>
#include <QPushButton>
#include <QComboBox>
#include "QBVHPlayer.h"
#include "QSketchPad.h"
#include "qpushbutton.h"
#include "QD3DScene.h"

/*ƥ�����㷨 @wy */
#include "QSketchSearch.h"
#include "graphwidget.h"
#include "QSketchPadTest.h"

//# define DATA_BASE_FILE  "BVH1_CMU_ViewAngle.txt"//"cmuDataBase.txt"//"BVH1_CMU.txt"
//# define DATA_BASE_FILE  "BVH1_CMU_ViewAngle_walk.txt"
//# define DATA_BASE_FILE  "BVH1_CMU_ViewAngle_run.txt"
//# define DATA_BASE_FILE  "BVH1_CMU_ViewAngle_style.txt"
# define DATA_BASE_FILE  "STYLE.txt"

class MainWindow : public QMainWindow
{
    Q_OBJECT

protected:
    VOID			mousePressEvent(QMouseEvent * event);
    VOID			paintEvent(QPaintEvent * event);
private:
    QString _AssetDirectory;
    QBVHPlayer *			_pBVHPlayer;
    QSketchPad *			_pSketchPad;
    vector<QSketchPad *>	_DisplayPads;
    QSlider	*				_pSlider;
    QPushButton *			_pPlayButton;
    QPushButton *			_pPauseButton;
    QPushButton *			_pStopButton;
    QMenu *					_FileMenu;

    QComboBox*			    _pComboBox;/*ƥ�����㷨 @wy */
    QComboBox*			    _pComboBoxLimb;/*ƥ�����㷨 @wy */

    VOID					_SetupUI(void);
public:
    MainWindow(QWidget *parent = 0);
    ~MainWindow();

    /*QPaintEngine *	paintEngine() const;*/


    /*ƥ�����㷨 @wy */
private:
    QSketchSearch*			_pSketchSearch;
    void					_SetupSearch(void);
    int						_LastPadId;
    GraphWidget*		    _pGraphWidget;
    QSketchPadTest*			_pSketchPadTest;

public slots:
    void					AddStroke();
    void					PreviewPad(int);//����id��������,Ԥ��3d
    void					AjustSkeleton();
    void					ChangeKeyWord();
    void					ChangeMainLimb();
};

