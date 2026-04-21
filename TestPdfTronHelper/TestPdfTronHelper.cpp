// TestPdfTronHelper.cpp : 定义控制台应用程序的入口点。
//

#include "stdafx.h"
#include "TestPdfTronHelper.h"
#include "../PdfTronHelper/PdfTronHelper.h"



#pragma comment(lib,"../Release/PdfTronHelper.lib")
#pragma comment(lib,"../PdfTronHelper/Lib/PDFNetC.lib")


#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// 唯一的应用程序对象

CWinApp theApp;

using namespace std;



int _tmain(int argc, TCHAR* argv[], TCHAR* envp[])
{
	int nRetCode = 0;

	setlocale(LC_ALL, "chs");
	// 初始化 MFC 并在失败时显示错误
	if (!AfxWinInit(::GetModuleHandle(NULL), NULL, ::GetCommandLine(), 0))
	{
		// TODO: 更改错误代码以符合您的需要
		_tprintf(_T("错误: MFC 初始化失败\n"));
		nRetCode = 1;
	}
	else
	{
		// TODO: 在此处为应用程序的行为编写代码。
// 		if (argc == 1)
// 		{
// 			printf("param:pdfath PagesPerPaper from to orientation\n");
// 			return 0;
// 		}
#if 0
		CPdfTronHelper::InitLib();
		//CPdfTronHelper::WordToPdf("D:\\aa\\22222.doc","D:\\aa\\22222.pdf");
		CPdfTronHelper helper;
		string sPdf = "E:\\MyProject\\vs2008PackPrj\\Release\\aa.pdf";
		string sSavePdf = "E:\\MyProject\\vs2008PackPrj\\Release\\aa1.pdf";

		//if (helper.Open("E:\\MyProject\\vs2015TestPrj\\PDFNetC\\Samples\\Release\\fff.pdf"))
		if (helper.Open(sPdf))
		{
			helper.PdfOptimize(sSavePdf);
		}
		CPdfTronHelper::ReleaseLib();
		return 0;
#endif

#if 1
		CPdfTronHelper::InitLib();
		

		CPdfTronHelper helper;
		string sPdf = "E:\\MyProject\\vs2008PackPrj\\Release\\";
		string sSavePdf = "E:\\MyProject\\vs2008PackPrj\\Release\\";
		sPdf.append(argv[1]);
		sSavePdf.append(argv[2]);
	


		//if (helper.Open("E:\\MyProject\\vs2015TestPrj\\PDFNetC\\Samples\\Release\\fff.pdf"))
		if (helper.Open(sPdf))
		{
		
			helper.Pdf2EmbeddedFontPdf(sSavePdf,false);
			helper.Close();
#if 0
			printf("======open suc\n");
			//string sOutPdf = "E:\\MyProject\\vs2015TestPrj\\PDFNetC\\Samples\\Release\\ori_edit.pdf";
			string sOutPdf = argv[2];
			BOOL bRet = helper.Pdf2EmbeddedFontPdf(sOutPdf);
			printf("========bRet=%d\n", bRet);
			helper.Close();
#endif
		}
		CPdfTronHelper::ReleaseLib();


#else

// 		CPdfTronHelper::InitLib();
// 		CPdfTronHelper helper;
// 		string sPdf = ".\\";
// 		sPdf.append(argv[1]);
// 		int nPagesPerPaper = atoi(argv[2]);
// 		int nFrom = atoi(argv[3]);
// 		int nTo = atoi(argv[4]);
// 		int nOrientation = atoi(argv[5]);
// 		
// 		printf("=============nFrom=%d,nTo=%d\n",nFrom,nTo);
// 
// 		//if (helper.Open("E:\\MyProject\\vs2015TestPrj\\PDFNetC\\Samples\\Release\\fff.pdf"))
// 		if (helper.Open(sPdf))
// 		{
// 			//helper.PdfAllInOne("E:\\MyProject\\vs2008PackPrj\\Release\\new.pdf",nFrom,nTo,nPagesPerPaper,9,nOrientation);
// 			helper.Close();
// 
// 			printf("======open suc\n");
// 			//string sOutPdf = "E:\\MyProject\\vs2015TestPrj\\PDFNetC\\Samples\\Release\\ori_edit.pdf";
// 			string sOutPdf = argv[2];
// 			BOOL bRet = helper.Pdf2EmbeddedFontPdf(sOutPdf);
// 			printf("========bRet=%d\n", bRet);
// 		}
// 		CPdfTronHelper::ReleaseLib();
#endif
	}

	return nRetCode;
}
