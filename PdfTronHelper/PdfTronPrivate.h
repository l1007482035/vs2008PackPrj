#pragma once

#include <set>
#include <PDF/PDFDoc.h>
#include <PDF/ElementWriter.h>
#include <PDF/ElementReader.h>
#include <map>

using namespace pdftron;
using namespace pdftron::PDF;

class CPdfTronHelper;
typedef std::set<pdftron::UInt32> XObjSet;

//处理多合一打印时的页面缩放和位置参数
typedef struct tag_AllPageInOneParam
{
	double rotate_radians;
	double scale;
	double x_offset;
	double y_offset;

}AllPageInOneParam, *PAllPageInOneParam;

class CPdfTronPrivate
{
	friend CPdfTronHelper;
public:
	CPdfTronPrivate(CPdfTronHelper* parent);
	~CPdfTronPrivate();

	static BOOL InitLib();
	static BOOL ReleaseLib();
	static BOOL WordToPdf(const std::string sInWordPath,const std::string sOutPdfPath,bool bDelOri = false);
	BOOL Open(std::string sPdfPath);
	BOOL Close();
	BOOL IsPdfA();
	BOOL Pdf2EmbeddedFontPdf(const std::string sOutPdfPath,bool bDelOri = false);
	BOOL PdfOptimize(const std::string sOutPdfPath,bool bDelOri = false);

	BOOL PdfAllInOne(const std::string sOutPdfPath,int nFrom,int nTo,int nPagesPerPaper,DWORD dwPaperSize,WORD nOrientation);//多合一
	void GetPaperSize(WORD wPaperSize,WORD nOrientation,double& fPaperWidth,double& fPaperHeight);


private:
	BOOL GetSysFontNameInfoByName(std::wstring& wsFontNameZh, std::wstring& wsFontNameEn, const std::wstring wsFontName);
	BOOL GetSysFontPathByName(std::wstring& wsFontPath, const std::wstring wsFontName);
	static void replace_str(std::string& str, const std::string& to_replaced, const std::string& newchars);
	static void replace_wstr(std::wstring& str, const std::wstring& to_replaced, const std::wstring& newchars);
	void ProcessElements(ElementReader& reader, ElementWriter& writer, XObjSet& visite,std::map<std::string,int>* pFontNameMap = NULL);
	std::wstring ConvertToUnicodeStr(std::string sStrOri);
	void getAllPageInOneParam(WORD nPagesPerPaper,int nCurrentPage,double page_w, double page_h, double paper_w, double paper_h, AllPageInOneParam* param);


private:
	CPdfTronHelper* q_ptr;
	static BOOL m_bHasInit;
	pdftron::PDF::PDFDoc* m_pDoc;
	std::string m_sPdfPath;
	static CCriticalSection2 m_cs4Lib;
};

