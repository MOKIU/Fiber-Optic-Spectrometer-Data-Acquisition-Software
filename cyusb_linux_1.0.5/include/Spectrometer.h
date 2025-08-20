#pragma once
#define SIMULATOR false
//#define SIMULATOR true

#pragma execution_character_set("utf-8")

#pragma comment (lib,"JYCWrapper.lib")
#pragma comment (lib,"setupapi.lib")
#pragma comment(lib,"User32.lib")
#pragma comment(lib,"CyAPI.lib")

//#pragma comment (lib,"SpectrographDll.lib") // 无效

#include <QDialog>
// #include "ui_Spectrometer.h"
#include <Windows.h>
#include "JYCWrapper.h"
#include "CyAPI.h"
#include <iostream> 
#include <QMutex>
#include<QThread>
#include<QDateTime>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QDebug>
#include "SpectrographDll.h"
#include <QWaitCondition>
#include <QtConcurrent> 


void writeToLog(const QString& text);
double* generate_linear_space(double start, double end, size_t num);

double* meanFilter(double* inputVector, int length, int d);//均值滤波
QVector<double> meanFilter(const QVector<double>& inputVector, int d);

double* removeBackground(double* inputVector, int length);//基底去除算法
QVector<double>  removeBackground(QVector<double> inputVector);//基底去除算法


class SpecWorkerThread : public QThread {
	Q_OBJECT

public:
	JYCWrapper* jyc_wrapper;
	SPECTRUM sp_sturts_temp;//当前临时光谱
	WAVELENGTH wavelength;//当前临时光谱波长
	double wave_min;//最小波长
	double wave_max;//最大波长
	int meanFilterWindow;//滤波窗口大小
	bool isRemoveBackground;//基底去除
	//double* dataValueBuffer;//存储光谱数据的buffer

	unsigned int integrationTime;//积分时间
	unsigned int delaytime;//平均次数-> 改为延迟时间
	// double specRatio[5];//光谱系数

	QMutex mutex;
	QWaitCondition condition;
	bool workStartFlag; // 线程是否可用
	bool monitorFlag;//监听模式

	QString savePath;//保存路径

	bool singleCaptureFinishedFlag;//单次捕获结束标志，防止停止线程捕获时出现先关闭相机再读取数据的情况
	bool quitFlag;//退出标志
	// 获取默认线程池并设置最大线程数
	QThreadPool* threadPool = QThreadPool::globalInstance();
	

	SpecWorkerThread(QObject* parent, JYCWrapper* wrapper) : QThread(parent), jyc_wrapper(wrapper), meanFilterWindow(1), integrationTime(1), delaytime(0), savePath("") {
		sp_sturts_temp.spectrum = new double[2048];//最大存储2048数据
		memset(sp_sturts_temp.spectrum, 0, 2048 * sizeof(double));
		//memset(dataValueBuffer, 0, 2048 * sizeof(double));
		// memset(specRatio, 0, 5 * sizeof(double));

		wavelength.wavelength = new double[2048];//存储光谱波长
		memset(wavelength.wavelength, 0, 2048 * sizeof(double));
		wavelength.length = 0;
		wave_min = 0;
		wave_max = 0;
		quitFlag = false;
		isRemoveBackground = false;
		monitorFlag = false;
		singleCaptureFinishedFlag = true;
		workStartFlag = false;//
		condition.wakeOne();


		threadPool->setMaxThreadCount(QThread::idealThreadCount());
	}

	~SpecWorkerThread()
	{
		stopCapture();
		quitFlag = true;
		this->quit();
		this->wait();
		delete sp_sturts_temp.spectrum;
	}

	void readWavelength()
	{
		double specRatio[5];//光谱系数
		memset(specRatio, 0, 5 * sizeof(double));
		//读取系数
		Spectrograph_ReadRatio(specRatio);
		for (int i = 0; i < 2048; ++i) {
			// double xVal = sp_sturts_temp.spectrum[i];
			wavelength.wavelength[i] = (specRatio[0] + specRatio[1] * i + specRatio[2] * i * i + specRatio[3] * i * i * i + specRatio[4] * i * i * i * i);
			// qDebug() << wavelength.wavelength[i];
		}
		wavelength.length = 2048;
		wave_min = wavelength.wavelength[0];
		wave_max = wavelength.wavelength[2047];
	}

	// void start_work(int meanFilterWindow=1, unsigned int delaytime=0, unsigned int integrationTime=3, bool removeBackground=false)
	// {
	// 	// mutex.lock();
	// 	
	// 	if (meanFilterWindow % 2 == 0) meanFilterWindow = meanFilterWindow + 1;
	// 	this->meanFilterWindow = meanFilterWindow;
	// 	this->delaytime = delaytime;
	// 	this->isRemoveBackground = removeBackground;
	// 	this->integrationTime = integrationTime;
	//
	// 	// setParams();//测试 只写入一次参数
	// 	this->workStartFlag = true;
	//
	// 	// mutex.unlock();
	// }
	//
	// void stop_work()
	// {
	// 	// mutex.lock();
	// 	this->workStartFlag = false;
	// 	// mutex.unlock();
	// }

	//获取当前光谱的copy
	bool getCurrentSpectrumCopy(SPECTRUM & targer)
	{
		if (sp_sturts_temp.length==0)
		{
			targer.length = 0;
			return false;
		}
		else
		{
			// mutex.lock();
			// targer.spectrum = new double[sp_sturts_temp.length];
			memcpy(targer.spectrum, sp_sturts_temp.spectrum, sp_sturts_temp.length* sizeof(double));
			targer.length = sp_sturts_temp.length;
			// mutex.unlock();
			return true;
		}

		
	}

	static void writeArrayToFile(double* array, int length, const QString& filename) {
		QFile file(filename);
		if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
			QTextStream out(&file);

			// 追加时间戳
			QDateTime currentTime = QDateTime::currentDateTime();
			out << currentTime.toString("yyyy-MM-dd-HH-mm-ss-zzz") << "\t"; // 时间格式化为年-月-日 小时:分钟:秒.毫秒

			for (int i = 0; i < length; ++i) {
				out << array[i];
				if (i < length - 1) {
					out << "\t";
				}
			}
			out <<'\n';
			file.close();
		}
		else {
			// 文件打开失败，你可以在这里添加错误处理代码
		}
	}

	static void writeArrayToFile2(SPECTRUM spec, WAVELENGTH wave,  const QString& savepath) {
		int length = spec.length;

		//filename为文件夹
		// QString savepath = filename + "/" + QDateTime::currentDateTime().toString("yyyy-MM-dd-HH-mm-ss-zzz") + ".txt";//

		QFile file(savepath);
		if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
			QTextStream out(&file);

			for (int i = 0; i < length; ++i) {
				out << wave.wavelength[i];
				out << "\t";
				out << spec.spectrum[i];
				if (i < length - 1) {
					out << "\n";
				}
			}
			
			// out << '\n';
			file.close();

			delete spec.spectrum;
		}
		else {
			// 文件打开失败，你可以在这里添加错误处理代码
			qDebug() << "error";
		}
	}


	// void recordSpectra(bool startRecord,  QString path = QString())
	// {
	// 	if (startRecord == false)
	// 	{
	// 		savePath = "";
	// 		return;
	// 	}
	//
	// 	if (savePath.isEmpty())
	// 	{
	// 		savePath = QDateTime::currentDateTime().toString("yyyy-MM-dd-HH-mm-ss-zzz");
	// 	}
	// }


	void startCapture(int meanFilterWindow = 1, unsigned int delaytime = 0, unsigned int integrationTime = 3, bool removeBackground = false,QString savePath="",bool isMonitoring=false)
	{
		if (workStartFlag)
		{
			//先停止捕获 再启动
			stopCapture();
		}

		//光谱仪非工作时间 可以设置参数
		if (!workStartFlag)
		{
			//测试 只写入一次参数
			if (meanFilterWindow % 2 == 0) meanFilterWindow = meanFilterWindow + 1;
			this->meanFilterWindow = meanFilterWindow;
			this->delaytime = delaytime; // 改为延迟时间
			this->isRemoveBackground = removeBackground;
			this->integrationTime = integrationTime;
			this->savePath = savePath;

			//设置积分时间
			unsigned int Para[6] = { 0x0100,integrationTime,delaytime }; // 0x0100表示读取
			// if (!Spectrograph_Write(Para, 0))
			// if (!Spectrograph_Write_continue(Para, 0))
			// {
			// 	qDebug() << "setting failed.";
			// }

			if (!Spectrograph_Write_continue_OUT(Para, 0))
			{
				qDebug() << "setting failed.";
			}

			workStartFlag = true; //启动捕获
		}

	}

	void stopCapture()
	{
		workStartFlag = false;
		while (true)
		{
			//循环中单次捕获结束后才可以发送指令
			if (singleCaptureFinishedFlag)
			{
				// QThread::msleep(1);
				break;
			}
		}
		// Spectrograph_Stop();//下位机指令
		Spectrograph_Stop_continue();//下位机指令
		savePath = "";
	}


	void getSpectrum()
	{

		// QTime timer;
		// timer.start();

		// //设置积分时间
		// unsigned int Para[6] = { 0x0100,integrationTime,averageNum }; // 0x0100表示读取
		// if (!Spectrograph_Write(Para, 0))
		// {
		// 	qDebug() << "setting failed.";
		// }

		// int elapsed = timer.elapsed();
		// qDebug() << "Write params" << elapsed << "milliseconds to execute.";

		// timer.start();
		//unsigned int DataValue[2048];
		mutex.lock();
		if (!Spectrograph_Read(sp_sturts_temp.spectrum, 0))
		{
			//数据处理,分析
			qDebug() << "read failed!";
			sp_sturts_temp.spectrum = nullptr;
			sp_sturts_temp.length = 0;
		}
		else
		{
			sp_sturts_temp.length = 2048;

			//要用65525减去光谱数据 //新版测试 不需要处理，原始数据已正确
			// for (int i = 0; i < 2048; ++i) {
			// 	// sp_sturts_temp.spectrum[i] = 65535 - sp_sturts_temp.spectrum[i];
			// 	sp_sturts_temp.spectrum[i] = sp_sturts_temp.spectrum[i];
			// }
		}
		mutex.unlock();


		if (sp_sturts_temp.length > 0)
		{


			if (!savePath.isEmpty())
			{
				QString singleFileSavepath = savePath + "/" + QDateTime::currentDateTime().toString("yyyy-MM-dd-HH-mm-ss-zzz") + ".txt";//

				//直接读取共享数据写入，假设相邻文件光谱相似（每秒200多文件）
				// QtConcurrent::run(threadPool, writeArrayToFile2, sp_sturts_temp, wavelength, singleFileSavepath); 


				//严格区分光谱数据，但速度较慢（每秒100多个文件）
				SPECTRUM specBuffer;
				specBuffer.spectrum = new double[sp_sturts_temp.length];
				specBuffer.length = sp_sturts_temp.length;
				memcpy(specBuffer.spectrum, sp_sturts_temp.spectrum, sp_sturts_temp.length * sizeof(double));
				QtConcurrent::run(threadPool,writeArrayToFile2, specBuffer, wavelength, singleFileSavepath);
				
				// writeArrayToFile2( sp_sturts_temp, wavelength, savePath);
				// emit saveSpectrumOK(savePath);
			}
			else
			{
				//double* spec = meanFilter(spectemp, sp_sturts.length, meanFilterWindow);
				double* spec = meanFilter(sp_sturts_temp.spectrum, sp_sturts_temp.length, meanFilterWindow);

				if (isRemoveBackground)
				{
					//应用基底去除算法 应用到spec
					spec = removeBackground(spec, sp_sturts_temp.length);

				}

				memcpy(sp_sturts_temp.spectrum, spec, sp_sturts_temp.length * sizeof(double));
				//delete spectemp;
				//delete sp_sturts.spectrum;
				if (meanFilterWindow > 1)
				{
					delete[] spec;
				}
				//sp_sturts_temp.length = sp_sturts.length;
				// qDebug() << QDateTime::currentDateTime().toString("yyyy-MM-dd-HH-mm-ss-zzz");
			}
		}

		

		// emit dataReady();


		return;
	}

	//被动触发
	void getReceivedSpectrum()
	{
		//writeToLog(QString("开始获取光谱"));
		//SPECTRUM sp_sturts = jyc_wrapper->GetSpectrum(0); //默认0

		//设置积分时间
		unsigned int Para[6] = { 0x0100,integrationTime,0 }; // 0x0100表示读取
		if (!Spectrograph_Write(Para, 0))
		{
			qDebug() << "setting failed.";
		}

		//unsigned int DataValue[2048];
		if (!Spectrograph_Read(sp_sturts_temp.spectrum, 0))
		{
			//数据处理,分析
			qDebug() << "read failed!";
			sp_sturts_temp.spectrum = nullptr;
			sp_sturts_temp.length = 0;
		}
		else
		{
			sp_sturts_temp.length = 2048;
		}


		if (sp_sturts_temp.length > 0)
		{
			//根据系数计算真实数据
			for (int i = 0; i < 2048; ++i) {
				double xVal = sp_sturts_temp.spectrum[i];
				// sp_sturts_temp.spectrum[i] = 65535 - (specRatio[0] + specRatio[1] * xVal + specRatio[2] * xVal * xVal + specRatio[3] * xVal * xVal * xVal + specRatio[4] * xVal * xVal * xVal * xVal);
				sp_sturts_temp.spectrum[i] = 65535 - xVal;
			}

			if (!savePath.isEmpty())
			{
				//保存路径不为空，则开始保存数据.当执行保存模式时，只记录原始数据
				//writeArrayToFile(sp_sturts_temp.spectrum, sp_sturts_temp.length, savePath); //追加方式写入同一文件
				// writeArrayToFile2(sp_sturts_temp, wavelength, savePath);//每个光谱单独保存到一个txt中

				QtConcurrent::run(writeArrayToFile2, sp_sturts_temp, wavelength, savePath);
				// emit saveSpectrumOK(savePath);
			}
			else
			{
				//double* spec = meanFilter(spectemp, sp_sturts.length, meanFilterWindow);
				double* spec = meanFilter(sp_sturts_temp.spectrum, sp_sturts_temp.length, meanFilterWindow);

				if (isRemoveBackground)
				{
					//应用基底去除算法 应用到spec
					spec = removeBackground(spec, sp_sturts_temp.length);

				}

				memcpy(sp_sturts_temp.spectrum, spec, sp_sturts_temp.length * sizeof(double));
				//delete spectemp;
				//delete sp_sturts.spectrum;
				if (meanFilterWindow > 1)
				{
					delete[] spec;
				}
				//sp_sturts_temp.length = sp_sturts.length;
				// qDebug() << QDateTime::currentDateTime().toString("yyyy-MM-dd-HH-mm-ss-zzz");
			}
		}
		// emit dataReady();

		return;
	}


	void run() override
	{
		QTime timer;
		
		while (true)
		{
			if (workStartFlag)
			{
				singleCaptureFinishedFlag = false ;
				timer.start();
				// if (monitorFlag)
				// {
				// 	//监听模式
				// 	getReceivedSpectrum();
				// }
				// else
				// {
				
				getSpectrum();//常规读取光谱数据
				// }
				
				// workStartFlag = false;
				int elapsed = timer.elapsed();

				if (elapsed==0)
				{
					QThread::msleep(1);//0毫秒间隔导致卡死
				}

				if (elapsed>=2000)
				{
					//时间超过2秒，意味着没有返回数据
				}
				else
				{
					emit dataReady(elapsed);
				}

				singleCaptureFinishedFlag = true;// 单次读取光谱数据结束标志

				qDebug() << " total time" << elapsed << "milliseconds to execute.";
			}

			if (quitFlag) break;//线程退出判断标志
			
		}
	}


signals:
	void dataReady(int elapsed);
	// void saveSpectrumOK(QString path);

// public slots:
	
//	void workFinished(int result);
};


class Spectrometer : public QDialog
{
	Q_OBJECT

public:
	Spectrometer(QWidget *parent = nullptr);
	~Spectrometer();
	void init();
	int topWrapper; // 光谱仪编号 默认0
	bool isConnected; // 是否已连接上
	JYCWrapper* jyc_wrapper;

	SpecWorkerThread* specWorker;//处理获取光谱的耗时工作
	SPECTRUM spectrumBuffer;//缓冲区
	// void updateLabelColor();//设置label字体颜色

	void setSavePath(QString);//设置保存路径

	/*光谱仪一些可用属性*/
	int intergrationTime;//积分时间
	int averageCount;//平均次数
	int smoothCount;//平滑宽度
	//int electricalDarkCal;//是否减暗噪声  （0->false,1->true）
	//int lampState;//是否开灯（0->false,1->true）
	// WAVELENGTH wa_sturts;//波长
	// double* coeArr; //波长系数

	//double minWave;//截取波长 左  截取移至主界面
	//double maxWave;//截取波长 右  截取移至主界面

	/*光谱仪一些操作*/
	void connectSpectrometer(bool connectOrDisconnect); // 连接/关闭相机
	SPECTRUM GetSpectrum(); // 获取一条光谱
	WAVELENGTH GetWavelength(); // 获取波长
	// QVector<double> getMinMaxWavelength();//获取最小和最大
	// bool GetSpectrumWithoutWait(int meanFilterWindow = 1, int averageNum = 1, int integrationTime = 3, bool removeBackground = false); // 获取一条光谱，只发生信号，不获取数据
	//void GetSettings(); // 获取光谱仪参数
	// bool applySettings();// 应用光谱仪参数
	//void resetSettings();//重置所有参数

	
	// void setParams(int[]);
	// QList<int> getParams();


	//额外操作
	void startCapture(int meanFilterWindow,unsigned int delaytime, unsigned int integrationTime, bool removeBackground,QString savePath);//积分时间，延迟时间等
	void stopCapture();
	bool isCaputuring();//相机是否在捕获



public slots:
	/*按钮操作*/
	void on_btn_connect_clicked(bool checked); //连接 or 断开相机
	//void on_btn_resetSettings_clicked();//重置所有参数
	// void on_btn_applySettings_clicked();// 应用光谱仪参数
	//void on_btn_getSettings_clicked();//获取相机内置参数

	void slot_processReadyData(int elapsed);//处理线程返回数据

signals:
	void signal_receiveNewSpectrum(QVector<double>, QVector<double>, int elapsed);//信号，产生新光谱

private:
	// Ui::SpectrometerClass ui;
	QMutex mutex;

};
