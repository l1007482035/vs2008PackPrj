#pragma once
class CPdfTronPrivate;

class  CPdfTronHelper
{

public:
	CPdfTronHelper();
	~CPdfTronHelper();

	static BOOL InitLib();
	static BOOL ReleaseLib();
	static BOOL WordToPdf(const std::string sInWordPath,const std::string sOutPdfPath,bool bDelOri = false);
	BOOL Open(std::string sPdfPath);
	BOOL Close();
	BOOL IsPdfA();
	BOOL Pdf2EmbeddedFontPdf(const std::string sOutPdfPath,bool bDelOri = false);
	BOOL PdfOptimize(const std::string sOutPdfPath,bool bDelOri = false);
	BOOL GetSysFontNameInfoByName(std::wstring& wsFontNameZh, std::wstring& wsFontNameEn, const std::wstring wsFontName);
	BOOL PdfAllInOne(const std::string sOutPdfPath,int nFrom,int nTo,int nPagesPerPaper,DWORD dwPaperSize,WORD nOrientation);//∂‡∫œ“ª


private:
	CPdfTronPrivate* d_ptr;
};

