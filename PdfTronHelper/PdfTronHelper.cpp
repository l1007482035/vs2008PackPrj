#include "stdafx.h"
#include "PdfTronHelper.h"
#include "PdfTronPrivate.h"


CPdfTronHelper::CPdfTronHelper():d_ptr(new CPdfTronPrivate(this))
{

}

CPdfTronHelper::~CPdfTronHelper()
{
	delete d_ptr;
	d_ptr = NULL;
}

BOOL CPdfTronHelper::InitLib()
{
	return CPdfTronPrivate::InitLib();
}

BOOL CPdfTronHelper::ReleaseLib()
{
	return CPdfTronPrivate::ReleaseLib();
}

BOOL CPdfTronHelper::WordToPdf(const std::string sInWordPath,const std::string sOutPdfPath,bool bDelOri/* = false*/)
{
	return CPdfTronPrivate::WordToPdf(sInWordPath,sOutPdfPath,bDelOri);
}

BOOL CPdfTronHelper::Open(std::string sPdfPath)
{
	return d_ptr->Open(sPdfPath);
}

BOOL CPdfTronHelper::Close()
{
	return d_ptr->Close();
}

BOOL CPdfTronHelper::IsPdfA()
{
	return d_ptr->IsPdfA();
}

BOOL CPdfTronHelper::Pdf2EmbeddedFontPdf(const std::string sOutPdfPath,bool bDelOri)
{
	return d_ptr->Pdf2EmbeddedFontPdf(sOutPdfPath,bDelOri);
}

BOOL CPdfTronHelper::PdfOptimize(const std::string sOutPdfPath,bool bDelOri)
{
	return d_ptr->PdfOptimize(sOutPdfPath,bDelOri);
}



BOOL CPdfTronHelper::GetSysFontNameInfoByName(std::wstring& wsFontNameZh, std::wstring& wsFontNameEn, const std::wstring wsFontName)
{
	return d_ptr->GetSysFontNameInfoByName(wsFontNameZh,wsFontNameEn,wsFontName);
}

BOOL CPdfTronHelper::PdfAllInOne(const std::string sOutPdfPath,int nFrom,int nTo,int nPagesPerPaper,DWORD dwPaperSize,WORD nOrientation)//¶àºÏÒ»
{
	return d_ptr->PdfAllInOne(sOutPdfPath,nFrom,nTo,nPagesPerPaper,dwPaperSize,nOrientation);
}



