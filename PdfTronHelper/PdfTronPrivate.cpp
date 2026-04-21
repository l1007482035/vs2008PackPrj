
#include "stdafx.h"
#include "PdfTronPrivate.h"

#include <SDF/Obj.h>
#include <PDF/PDFNet.h>
#include <PDF/ElementBuilder.h>


#include <Filters/MappedFile.h>
#include <Filters/FilterReader.h>
#include <PDF/Optimizer.h>
#include <PDF/PDFA/PDFACompliance.h>
#include <SDF/SDFDoc.h>
#include <PDF/Convert.h>
#include <PDF/OfficeToPDFOptions.h>


#include <iostream>
#include <shlwapi.h>
#include <algorithm>
#include <fstream>
#include <algorithm>
#include <comutil.h> 
#include <map>
#pragma comment(lib, "comsuppw.lib")
#include <math.h>
#include <Eigen/Dense>

#define M_PI		  acos(-1.0)
#define M_PI_2        acos(-1.0)/2
#define M_PI_4        acos(-1.0)/4



#if(_MSC_VER == 1900)
#include<dwrite.h>
#pragma comment(lib,"dwrite.lib")
#endif

#include <sstream>

using namespace std;

using namespace SDF;
using namespace PDF;
using namespace Filters;
using namespace pdftron::PDF::PDFA;

BOOL CPdfTronPrivate::m_bHasInit = FALSE;
CCriticalSection2 CPdfTronPrivate::m_cs4Lib;


CPdfTronPrivate::CPdfTronPrivate(CPdfTronHelper* parent):q_ptr(parent)
{
	m_pDoc = NULL;
}


CPdfTronPrivate::~CPdfTronPrivate()
{
	if (m_pDoc)
	{
		delete m_pDoc;
		m_pDoc = NULL;
	}
	
}


BOOL CPdfTronPrivate::InitLib()
{
	CCriticalSection2::Owner lock(m_cs4Lib);
	if (m_bHasInit)
	{
		return TRUE;
	}
	BOOL bRet = TRUE;
	try
	{
		pdftron::PDFNet::Initialize();
	}
	catch (pdftron::Common::Exception& e)
	{
		bRet = FALSE;
		WriteFileLog("!!CPdfTronHelper::Init,fail,errmsg=%s", e.ToString().c_str());
	}
	m_bHasInit = TRUE;
	return bRet;
}

BOOL CPdfTronPrivate::ReleaseLib()
{
	CCriticalSection2::Owner lock(m_cs4Lib);
	if (!m_bHasInit)
	{
		return TRUE;
	}

	BOOL bRet = TRUE;
	try
	{
		pdftron::PDFNet::Terminate();
	}
	catch (pdftron::Common::Exception& e)
	{
		bRet = FALSE;
		WriteFileLog("!!CPdfTronHelper::ReleaseLib,fail,errmsg=%s", e.ToString().c_str());
	}
	m_bHasInit = FALSE;
	return bRet;

}

BOOL CPdfTronPrivate::WordToPdf(const std::string sInWordPath,const std::string sOutPdfPath,bool bDelOri/* = false*/)
{
#if 1
	try
	{
		std::string sInPath = sInWordPath;
		std::string sOutPath = sOutPdfPath;

		replace_str(sInPath, "\\", "/");
		replace_str(sOutPath, "\\", "/");

		// Start with a PDFDoc (the conversion destination)
		PDFDoc pdfdoc;

		OfficeToPDFOptions options;

		// set up smart font substitutions to improve conversion results
		// in situations where the original fonts are not available
		options.SetSmartSubstitutionPluginPath("./");

		// create a conversion object -- this sets things up but does not yet
		// perform any conversion logic.
		// in a multithreaded environment, this object can be used to monitor
		// the conversion progress and potentially cancel it as well
	
		DocumentConversion conversion = Convert::StreamingPDFConversion(
			pdfdoc, sInPath, &options);


		// Print the progress of the conversion.
		/*
		std::cout << "Status: " << conversion.GetProgress()*100 << "%, "
		<< conversion.GetProgressLabel() << std::endl;
		*/

		// actually perform the conversion
		// this particular method will not throw on conversion failure, but will
		// return an error status instead
		printf("==================1\n");
		while (conversion.GetConversionStatus() == DocumentConversion::eIncomplete)
		{
			conversion.ConvertNextPage();
			// print out the progress status as we go

			std::cout << "Status: " << conversion.GetProgress()*100 << "%, "
				<< conversion.GetProgressLabel() << std::endl;

		}
		printf("==================2\n");
		if(conversion.GetConversionStatus() == DocumentConversion::eSuccess)
		{
			int num_warnings = conversion.GetNumWarnings();

			// print information about the conversion 
			for (int i = 0; i < num_warnings; ++i)
			{
				std::cout << "Conversion Warning: " 
					<< conversion.GetWarningString(i) << std::endl;
			}

			printf("==================3\n");
			// save the result
			//printf("==================3,output_path=%s,output_filename=%s\n", output_path.ConvertToUtf8().c_str(), output_filename.ConvertToUtf8().c_str());

			Optimizer::TextSettings text_settings;
			text_settings.EmbedFonts(true);
			text_settings.SubsetFonts(true);

			Optimizer::ImageSettings image_settings;
			image_settings.SetCompressionMode(Optimizer::ImageSettings::e_jpeg);
			image_settings.SetQuality(5);

			// Set the output dpi to be standard screen resolution
			//image_settings.SetImageDPI(144, 96);

			// this option will recompress images not compressed with
			// jpeg compression and use the result if the new image
			// is smaller.
			image_settings.ForceRecompression(true);

			Optimizer::OptimizerSettings opt_settings;
			opt_settings.SetTextSettings(text_settings);
			opt_settings.SetColorImageSettings(image_settings);
			opt_settings.SetGrayscaleImageSettings(image_settings);


			// use the same settings for both color and grayscale images
			Optimizer::Optimize(pdfdoc, opt_settings);


			//Optimizer::Optimize(pdfdoc);
			pdfdoc.Save(sOutPath, SDF::SDFDoc::e_linearized, NULL);
			// done
			std::cout << "Saved " << sOutPath << std::endl;
			if (bDelOri)
			{
				::DeleteFileA(sInPath.c_str());
			}
		}
		else
		{
			std::cout << "Encountered an error during conversion: " 
				<< conversion.GetErrorString() << std::endl;
		}
	}
	catch (Common::Exception& e)
	{
		std::cout << e << std::endl;
	}
	catch (...)
	{
		std::cout << "Unknown Exception" << std::endl;
	}
#endif
}

BOOL CPdfTronPrivate::IsPdfA()
{
	if (!m_pDoc)
	{
		WriteFileLog("!!CPdfTronPrivate::IsPdfA,pdfdoc is null");
		return FALSE;
	}
	BOOL bRet = FALSE;
	try
	{
		PDFACompliance::Conformance conformance = PDFACompliance::GetDeclaredConformance(*m_pDoc);
		if (conformance != PDFACompliance::e_NoConformance)
		{
			WriteFileLog("!!CPdfTronPrivate::IsPdfA,input_filename[%s] is pdfa", m_sPdfPath.c_str());
			bRet = TRUE;
		}
	}
	catch (pdftron::Common::Exception& e)
	{
		WriteFileLog("!!CPdfTronHelper::IsPdfA,fail,errmsg=%s", e.ToString().c_str());
		bRet = FALSE;
	}

	return bRet;
}

BOOL CPdfTronPrivate::Open(std::string sPdfPath)
{
	BOOL bRet = TRUE;
	m_sPdfPath = sPdfPath;
	replace_str(m_sPdfPath,"\\","/");
	WriteFileLog("CPdfTronPrivate::Open,1,m_sPdfPath=%s", m_sPdfPath.c_str());
	try
	{
		m_pDoc = new PDFDoc(UString(m_sPdfPath));
		WriteFileLog("CPdfTronPrivate::Open,1.1");
		m_pDoc->InitSecurityHandler();
		WriteFileLog("CPdfTronPrivate::Open,1.2");
	}
	catch (pdftron::Common::Exception& e)
	{
		WriteFileLog("!!CPdfTronPrivate::Open,fail,ermsg=%s", e.ToString().c_str());
		bRet = FALSE;
	}
	WriteFileLog("CPdfTronPrivate::Open,2,end");
	return bRet;
}

BOOL CPdfTronPrivate::Close()
{
	if (!m_pDoc)
	{
		return FALSE;
	}
	BOOL bRet = TRUE;
	try
	{
		m_pDoc->Close();
	}
	catch (pdftron::Common::Exception& e)
	{
		WriteFileLog("!!CPdfTronPrivate::Close,fail,ermsg=%s", e.ToString().c_str());
		bRet = FALSE;
	}
	return bRet;

}

struct NAMERECORD {
	USHORT platformID;
	USHORT encodingID;
	USHORT languageID;
	USHORT nameID;
	USHORT length;
	USHORT offset;
};
#define SWAPBYTES(w)  ( ((USHORT)((w)[0]) << 8) | (w)[1])

struct ST_FONTNAME {
	wstring wsEn;
	wstring wsZh;
};

int CALLBACK NEnumFontNameProc(LOGFONTA* plf, TEXTMETRIC* /*ptm*/, INT /*nFontType*/, LPARAM lParam/**/)
{
	ST_FONTNAME* pFont = (ST_FONTNAME*)lParam;
	if (!pFont)
	{
		return 0;
	}
	std::string sFontName = plf->lfFaceName;
	if (sFontName.empty())
		return 1;
	if (sFontName.substr(0,1) == "@")
		return 1;
	HDC hdc=GetDC(NULL);
	HFONT hfont = CreateFontIndirectA(plf);

	if(hfont) 
	{
		HFONT hfontOld = (HFONT)::SelectObject(hdc, hfont);
		if(hfontOld)
		{
			DWORD dw = ::GetFontData(hdc, 'eman', 0, NULL, 0);
			if(dw != GDI_ERROR) 
			{
				LPBYTE lpv = (BYTE *)malloc(dw);
				if(lpv) 
				{
					dw = ::GetFontData(hdc, 'eman', 0, lpv, dw);
					if(dw != GDI_ERROR) 
					{
						UINT offset = 0;
						USHORT format, count, stringOffset;
						NAMERECORD * rgNR;

						format = SWAPBYTES(&lpv[offset]);
						offset += sizeof(USHORT);
						count = SWAPBYTES(&lpv[offset]);
						offset += sizeof(USHORT);
						stringOffset = SWAPBYTES(&lpv[offset]);
						offset += sizeof(USHORT);

						rgNR = (struct NAMERECORD *)calloc(count, sizeof(NAMERECORD));

						for(int i = 0; i < count; i++)
						{
							rgNR[i].platformID = SWAPBYTES(&lpv[offset]);
							offset += sizeof(USHORT);
							rgNR[i].encodingID = SWAPBYTES(&lpv[offset]);
							offset += sizeof(USHORT);
							rgNR[i].languageID = SWAPBYTES(&lpv[offset]);
							offset += sizeof(USHORT);
							rgNR[i].nameID   = SWAPBYTES(&lpv[offset]);
							offset += sizeof(USHORT);
							rgNR[i].length   = SWAPBYTES(&lpv[offset]);
							offset += sizeof(USHORT);
							rgNR[i].offset   = SWAPBYTES(&lpv[offset]);
							offset += sizeof(USHORT);

							if(rgNR[i].languageID==0 && rgNR[i].nameID==4)//Full font name
							{
								std::string  strEngName((LPCSTR)(lpv+stringOffset+rgNR[i].offset),rgNR[i].length);
								std::string strLogName = plf->lfFaceName;
								std::wstring wsEng = MultiByteToUnicode(strEngName.c_str());
								std::wstring wsZh = MultiByteToUnicode(strLogName.c_str());
								//printf("==========strEngName=%s,strLogName=%s\n",strEngName.c_str(),strLogName.c_str());
								//wprintf(L"=============wsEng=%s,wsZh=%s\n",wsEng.c_str(),wsZh.c_str());
								pFont->wsEn = wsEng;
								pFont->wsZh = wsZh;
								break;
							}
						}
						free(rgNR);
					}
					free(lpv);
				}
			}
			::SelectObject(hdc, hfontOld);
		}
		::DeleteObject(hfont);
	}
	ReleaseDC(NULL, hdc);
	return 1; //EnumFontFamilies 返回值由此回调返回决定
}

BOOL CPdfTronPrivate::GetSysFontNameInfoByName(std::wstring& wsFontNameZh, std::wstring& wsFontNameEn, const std::wstring wsFontName)
{
	HDC dc=::GetDC(NULL);
	std::string sName = UnicodeToMultiByte(wsFontName.c_str());
	ST_FONTNAME fontName;
	::EnumFontsA((HDC)dc,sName.c_str(), (FONTENUMPROCA)NEnumFontNameProc, (LPARAM)&fontName);
	wsFontNameEn = fontName.wsEn;
	wsFontNameZh = fontName.wsZh;
	::ReleaseDC(NULL, dc);
	if (wsFontNameEn.empty() || wsFontNameZh.empty())
	{
		return FALSE;
	}
	return TRUE;
#if(_MSC_VER == 1900)
	BOOL bRet = FALSE;
	IDWriteFontCollection* pFontCollection = NULL;
	IDWriteFactory* pDWriteFactory = NULL;
	IDWriteFontFamily* pFontFamily = NULL;
	IDWriteLocalizedStrings* pFamilyNames = NULL;
	HRESULT hr = S_OK;
	do
	{
		hr = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,
			__uuidof(IDWriteFactory),
			reinterpret_cast<IUnknown**>(&pDWriteFactory));
		if (FAILED(hr) || !pDWriteFactory)
		{
			break;
		}

		hr = pDWriteFactory->GetSystemFontCollection(&pFontCollection);
		if (FAILED(hr) || !pFontCollection)
		{
			break;
		}
		UINT32 nIdx = -1;
		BOOL bExist = FALSE;
		hr = pFontCollection->FindFamilyName(wsFontName.c_str(), &nIdx, &bExist);
		if (FAILED(hr) || !bExist)
		{
			break;
		}

		hr = pFontCollection->GetFontFamily(nIdx, &pFontFamily);

		if (FAILED(hr) || !pFontFamily)
		{
			break;
		}

		hr = pFontFamily->GetFamilyNames(&pFamilyNames);
		if (FAILED(hr) || !pFamilyNames)
		{
			break;
		}
		UINT32 nLength = 0;
		UINT32 nLangIdex = 0;
		hr = pFamilyNames->GetStringLength(nLangIdex, &nLength);
		wchar_t* pNameEn = new wchar_t[nLength + 1];
		pFamilyNames->GetString(nLangIdex, pNameEn, nLength + 1);
		wsFontNameEn = pNameEn;
		delete[] pNameEn;
		pNameEn = NULL;
		//wprintf(L"===============wsFontNameEn=%s\n", wsFontNameEn.c_str());

		bExist = FALSE;
		wchar_t localeName[LOCALE_NAME_MAX_LENGTH];
		// Get the default locale for this user.
		int defaultLocaleSuccess = GetUserDefaultLocaleName(localeName, LOCALE_NAME_MAX_LENGTH);
		if (!defaultLocaleSuccess)
		{
			break;
		}
		hr = pFamilyNames->FindLocaleName(localeName, &nLangIdex, &bExist);
		if (FAILED(hr) || !bExist)
		{
			hr = pFamilyNames->FindLocaleName(L"en-us", &nLangIdex, &bExist);
		}
		if (!bExist)
		{
			nLangIdex = 0;
		}
		nLength = 0;

		if (FAILED(hr))
		{
			break;
		}
		hr = pFamilyNames->GetStringLength(nLangIdex, &nLength);
		if (FAILED(hr))
		{
			break;
		}

		wchar_t* pNameZh = new wchar_t[nLength + 1];

		hr = pFamilyNames->GetString(nLangIdex, pNameZh, nLength + 1);
		wsFontNameZh = pNameZh;
		//wprintf(L"===============wsFontNameZh=%s\n", wsFontNameZh.c_str());
		delete[] pNameZh;
		pNameZh = NULL;

		bRet = TRUE;

	} while (0);

	if (pFamilyNames)
	{
		pFamilyNames->Release();
		pFamilyNames = NULL;
	}
	if (pFontFamily)
	{
		pFontFamily->Release();
		pFontFamily = NULL;
	}
	if (pFontCollection)
	{
		pFontCollection->Release();
		pFontCollection = NULL;
	}
	if (pDWriteFactory)
	{
		pDWriteFactory->Release();
		pDWriteFactory = NULL;
	}

	return bRet;
#endif
}

BOOL CPdfTronPrivate::GetSysFontPathByName(std::wstring& wsFontPath, const std::wstring wsFontName)
{
	WriteFileLog("CPdfTronPrivate::GetSysFontPathByName,wsFontName=%s", UnicodeToMultiByte(wsFontName.c_str()).c_str());
	wsFontPath.clear();
	BOOL bRet = FALSE;
	LPWSTR fontRegistryPath = L"Software\\Microsoft\\Windows NT\\CurrentVersion\\Fonts";
	HKEY hKey;
	LONG result;

	// Open Windows font registry key
	result = RegOpenKeyExW(HKEY_LOCAL_MACHINE, fontRegistryPath, 0, KEY_READ, &hKey);
	if (result != ERROR_SUCCESS) {
		return bRet;
	}

	DWORD maxValueNameSize, maxValueDataSize;
	result = RegQueryInfoKeyW(hKey, 0, 0, 0, 0, 0, 0, 0, &maxValueNameSize, &maxValueDataSize, 0, 0);
	if (result != ERROR_SUCCESS) {
		return bRet;
	}

	DWORD valueIndex = 0;
	LPWSTR valueName = new WCHAR[maxValueNameSize];
	LPBYTE valueData = new BYTE[maxValueDataSize];
	DWORD valueNameSize, valueDataSize, valueType;

	// Look for a matching font name
	do {
		valueDataSize = maxValueDataSize;
		valueNameSize = maxValueNameSize;
		result = RegEnumValueW(hKey, valueIndex, valueName, &valueNameSize, 0, &valueType, valueData, &valueDataSize);
		valueIndex++;
		if (result != ERROR_SUCCESS || valueType != REG_SZ) 
		{
			continue;
		}
		std::wstring wsValueName(valueName, valueNameSize);
		// Found a match
		if (_wcsnicmp(wsFontName.c_str(), wsValueName.c_str(), wsFontName.length()) == 0) {
			wsFontPath.assign((LPWSTR)valueData, valueDataSize);
			break;
		}
	} while (result != ERROR_NO_MORE_ITEMS);
	delete[] valueName;
	delete[] valueData;
	RegCloseKey(hKey);
	if (wsFontPath.empty()) {
		return bRet;
	}
	// Build full font file path
	WCHAR winDir[MAX_PATH];
	GetWindowsDirectoryW(winDir, MAX_PATH);
	std::wstringstream ss;
	ss << winDir << "\\Fonts\\" << wsFontPath;
	wsFontPath = ss.str();
	replace_wstr(wsFontPath, L"\\", L"/");
	bRet = TRUE;
	return bRet;
}

void CPdfTronPrivate::ProcessElements(ElementReader& reader, ElementWriter& writer, XObjSet& visited,map<std::string,int>* pFontNameMap)
{
	printf("CPdfTronPrivate::ProcessElements,1\n");
	for (Element element = reader.Next(); element; element = reader.Next()) 	// Read page contents
	{
		int nType = element.GetType();
		//printf("===========nType=%d\n", nType);
		switch (nType)
		{
		case Element::e_text: 				// Process text strings...
		{
#if 1
			const UString sText = element.GetTextString();
			int nLen = sText.GetLength();
			wstring sRet = ConvertToUnicodeStr(sText.ConvertToAscii());
			const UChar* pData = element.GetTextData();
			GState gs = element.GetGState();
			Font fontOld = gs.GetFont();
			const char*pFontName = fontOld.GetName();
			bool isEmbedded = fontOld.IsEmbedded();
			int nFontSize = gs.GetFontSize();
			int nFontType = fontOld.GetType();
			//printf("===========ProcessElements,pFontNameMap=%x,pFontName=%s,isEmbedded=%d,nFontType=%d\n", pFontNameMap,pFontName, isEmbedded, nFontType);
			string sFontName = pFontName;
			if (pFontNameMap)
			{
				//printf("===========ProcessElements,pFontName=%s\n",sFontName.c_str());
				pFontNameMap->insert(make_pair(sFontName,0));
			}
			//printf("===========pFontName=%s,isEmbedded=%d,nFontType=%d\n", pFontName, isEmbedded, nFontType);
			//wprintf(L"====sRet=%s\n", sRet.c_str());
			if (!isEmbedded)
			{
				//printf("==================fontold=%x\n", &fontOld);
				if (fontOld.GetType() == Font::e_Type0)
				{
					//sText.conv

					//gs.SetFont(fontNew, nFontSize);
					const Unicode* pBuf = sText.GetBuffer();
					int nUniLen = sText.GetLength();
					int nSize = sizeof(Unicode)*nUniLen;
					UChar *pDst = new UChar[nSize];
					for (int i = 0; i < nUniLen; i++)
					{
						int nIdx = i * 2;
						if (nIdx < nSize - 1)
						{
							pDst[nIdx] = HIBYTE(pBuf[i]);
							pDst[nIdx + 1] = LOBYTE(pBuf[i]);
						}
					}
					element.SetTextData(pDst, nSize);
					element.UpdateTextMetrics();
					delete[] pDst;
					pDst = NULL;
				}

			}
			else
			{
			}
#endif
			writer.WriteElement(element);
			break;
		}

		case Element::e_form:				// Process form XObjects
		{
			writer.WriteElement(element); // write Form XObject reference to current stream
			Obj form_obj = element.GetXObject();
			int nType = form_obj.GetType();
			//printf("======Element::e_form,nType=%d\n",nType);
			if (visited.find(form_obj.GetObjNum()) == visited.end()) // if this XObject has not been processed
			{
				// recursively process the Form XObject
				visited.insert(form_obj.GetObjNum());
				ElementWriter new_writer;
				reader.FormBegin();
				new_writer.Begin(form_obj);
				reader.ClearChangeList();
				new_writer.SetDefaultGState(reader);
				ProcessElements(reader, new_writer, visited,pFontNameMap);
				new_writer.End();
				reader.End();
			}
			break;
		}

		default:
			writer.WriteElement(element);
		}

	}
}

std:: wstring CPdfTronPrivate::ConvertToUnicodeStr(std::string sStrOri)
{
	transform(sStrOri.begin(), sStrOri.end(), sStrOri.begin(), ::tolower);
	unsigned char ucUnicode[2] = { 0 };	//可以保存一个Unicode字符和一个结束符
	int nCurrent = 0;
	int nUnicodeLen = sStrOri.length();
	wstring sRet;

	while (nCurrent < nUnicodeLen)
	{

		//在以上两种路径中，可能出现解析出问题的情况，json对【\】会转义成【\\】,所以跳过【\\】
		//if (szUnicode.GetAt(nCurrent) == '\\' && szUnicode.GetAt(nCurrent + 1) == '\\')
		if (sStrOri.at(nCurrent) == '\\' && (nCurrent + 1 < nUnicodeLen) && sStrOri.at(nCurrent + 1) == 'u')
		{
			ucUnicode[0] = strtol(sStrOri.substr(nCurrent + 4, 2).c_str(), NULL, 16);
			ucUnicode[1] = strtol(sStrOri.substr(nCurrent + 2, 2).c_str(), NULL, 16);

			nCurrent += 6;
			wchar_t tmp[2] = { 0 };
			memcpy(tmp, ucUnicode, sizeof(wchar_t));
			sRet.append(tmp);
		}
		else
		{
			char c = sStrOri.at(nCurrent);
			nCurrent += 1;
			wchar_t tmp[2] = { 0 };
			memcpy(tmp, &c, 1);
			sRet.append(tmp);
		}
	}
	return sRet;
}
/*param
*nPagesPerPaper:几合一
*nCurrentPage:当前页码
*page_w:文档宽
*page_h:文档宽
*paper_w:纸张宽
*paper_h:纸张高
*param:多合一最终变换参数(缩放、旋转、平移)
*/

void CPdfTronPrivate::getAllPageInOneParam(WORD nPagesPerPaper,int nCurrentPage,double page_w, double page_h, double paper_w, 
										   double paper_h, AllPageInOneParam* param)
{
	WriteFileLog("CPdfTronPrivate::getAllPageInOneParam,1,nPagesPerPaper=%d,nCurrentPage=%d,page_w=%f,page_h=%f,paper_w=%f,paper_h=%f"
		, nPagesPerPaper,nCurrentPage,page_w,page_h,paper_w,paper_h);
	if (nCurrentPage >= 0)
	{
		WORD paper_orientation = (paper_w < paper_h) ? DMORIENT_PORTRAIT : DMORIENT_LANDSCAPE;	//打印纸方向
		WORD page_orientation = (page_w < page_h) ? DMORIENT_PORTRAIT : DMORIENT_LANDSCAPE;		//打印内容方向
		int nMergePageIndex = nCurrentPage % nPagesPerPaper;	//nPageNum和nCurrentPage是0为第1页
		double fPageWidthAfter = 0.0, fPageHeightAfter =0.0;    //排版后每个页面逻辑上的宽和高
		double fRealPageWidthAfter = 0.0, fRealPageHeightAfter = 0.0;//排版后每个页面真实的宽和高
		double fLeftPointX = 0.0, fLeftPointY = 0.0;	//排版后x,y方向上的真实剩余的像素
		double fSpaceX = 0.0, fSpaceY = 0.0;  //排版后每个页面x,y方向的间距
		double fScaleX = 0.0, fScaleY = 0.0;//x,y缩放因子
		//WriteFileLog("CPdfTronPrivate::getAllPageInOneParam,nMergePageIndex=%d", nMergePageIndex);
		/*
		AllPageInOneParam
		x_offset,y_offset,rotate_radians,scale 的值根据画简图找规律计算得到
		*/
		switch (nPagesPerPaper)
		{
		case 1:	//一合一
			{
				//WriteFileLog("CPdfTronPrivate::getAllPageInOneParam,paper_orientation=%d,page_orientation=%d", paper_orientation,page_orientation);
				if (paper_orientation == DMORIENT_PORTRAIT && page_orientation == DMORIENT_PORTRAIT)
				{
					fPageWidthAfter = paper_w;
					fPageHeightAfter = paper_h;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - fRealPageWidthAfter;
					fLeftPointY = paper_h - fRealPageHeightAfter;
					fSpaceX = fLeftPointX / 2;
					fSpaceY = fLeftPointY / 2;
					param->x_offset = fSpaceX;
					param->y_offset = fSpaceY;
					param->rotate_radians = 0;	//0

				}
				else if (paper_orientation == DMORIENT_PORTRAIT && page_orientation == DMORIENT_LANDSCAPE)
				{
					fPageWidthAfter = paper_h;
					fPageHeightAfter = paper_w;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - fRealPageHeightAfter;
					fLeftPointY = paper_h - fRealPageWidthAfter;
					fSpaceX = fLeftPointX / 2;
					fSpaceY = fLeftPointY / 2;
					//WriteFileLog("====fLeftPointX=%f,fLeftPointY=%f,fSpaceX=%f,fSpaceY=%f",fLeftPointX,fLeftPointY,fSpaceX,fSpaceY);
					param->x_offset = fRealPageHeightAfter + fSpaceX;
					param->y_offset = fSpaceY;
					param->rotate_radians = M_PI_2 * 3;
					//WriteFileLog("getAllPageInOneParam,nCurrentPage=%d,paper_w=%f,paper_h=%f,fPageWidthAfter=%f,fPageHeightAfter=%f,rotate_radians=%f,x_offset=%f,y_offset=%f,scale=%f"
					//	, nCurrentPage, paper_w, paper_h, fPageWidthAfter,fPageHeightAfter, param->rotate_radians, param->x_offset, param->y_offset, param->scale);
				}
				else if (paper_orientation == DMORIENT_LANDSCAPE && page_orientation == DMORIENT_PORTRAIT)
				{
					fPageWidthAfter = paper_h;
					fPageHeightAfter = paper_w;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - fRealPageHeightAfter;
					fLeftPointY = paper_h - fRealPageWidthAfter;
					fSpaceX = fLeftPointX / 2;
					fSpaceY = fLeftPointY / 2;
					//WriteFileLog("====fLeftPointX=%f,fLeftPointY=%f,fSpaceX=%f,fSpaceY=%f",fLeftPointX,fLeftPointY,fSpaceX,fSpaceY);
					param->x_offset = fRealPageHeightAfter + fSpaceX;
					param->y_offset = fSpaceY;
					param->rotate_radians = M_PI_2 * 3;
					//WriteFileLog("getAllPageInOneParam,nCurrentPage=%d,paper_w=%f,paper_h=%f,fPageWidthAfter=%f,fPageHeightAfter=%f,rotate_radians=%f,x_offset=%f,y_offset=%f,scale=%f"
					//	, nCurrentPage, paper_w, paper_h, fPageWidthAfter,fPageHeightAfter, param->rotate_radians, param->x_offset, param->y_offset, param->scale);
				}
				else /*if (paper_orientation==DMORIENT_LANDSCAPE && page_orientation==DMORIENT_LANDSCAPE)*/
				{
					fPageWidthAfter = paper_w;
					fPageHeightAfter = paper_h;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - fRealPageWidthAfter;
					fLeftPointY = paper_h - fRealPageHeightAfter;
					fSpaceX = fLeftPointX / 2;
					fSpaceY = fLeftPointY / 2;
					//WriteFileLog("====fLeftPointX=%f,fLeftPointY=%f,fSpaceX=%f,fSpaceY=%f",fLeftPointX,fLeftPointY,fSpaceX,fSpaceY);
					param->x_offset = fSpaceX;
					param->y_offset = fSpaceY;
					param->rotate_radians = 0;
					//WriteFileLog("getAllPageInOneParam,nCurrentPage=%d,paper_w=%f,paper_h=%f,fPageWidthAfter=%f,fPageHeightAfter=%f,rotate_radians=%f,x_offset=%f,y_offset=%f,scale=%f"
					//	, nCurrentPage, paper_w, paper_h, fPageWidthAfter,fPageHeightAfter, param->rotate_radians, param->x_offset, param->y_offset, param->scale);
				}
			}
			break;
		case 2:	//二合一
			{
				//WriteFileLog("CPdfTronPrivate::getAllPageInOneParam,paper_orientation=%d", paper_orientation);
				if (paper_orientation == DMORIENT_PORTRAIT && page_orientation == DMORIENT_PORTRAIT)
				{
					fPageWidthAfter = paper_h / 2;
					fPageHeightAfter = paper_w;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - fRealPageHeightAfter;
					fLeftPointY = paper_h - 2 * fRealPageWidthAfter;
					fSpaceX = fLeftPointX / 2;
					fSpaceY = fLeftPointY / 3;
					param->x_offset = fRealPageHeightAfter + fSpaceX;
					param->y_offset = (nMergePageIndex)*fRealPageWidthAfter + (nMergePageIndex + 1)*fSpaceX;
					param->rotate_radians = M_PI_2 * 3;	//270

				}
				else if (paper_orientation == DMORIENT_PORTRAIT && page_orientation == DMORIENT_LANDSCAPE)
				{
					fPageWidthAfter = paper_w;
					fPageHeightAfter = paper_h / 2;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - fRealPageWidthAfter;
					fLeftPointY = paper_h - 2 * fRealPageHeightAfter;
					fSpaceX = fLeftPointX / 2;
					fSpaceY = fLeftPointY / 3;
					param->x_offset = 0;
					param->y_offset = (1-nMergePageIndex)*fRealPageHeightAfter + (2 - nMergePageIndex)*fSpaceY;
					param->rotate_radians = 0;
				}
				else if (paper_orientation == DMORIENT_LANDSCAPE && page_orientation == DMORIENT_PORTRAIT)
				{
					fPageWidthAfter = paper_w / 2;
					fPageHeightAfter = paper_h;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - 2 * fRealPageWidthAfter;
					fLeftPointY = paper_h - fRealPageHeightAfter;
					fSpaceX = fLeftPointX / 3;
					fSpaceY = fLeftPointY / 2;
					param->x_offset = (nMergePageIndex)*fRealPageWidthAfter + (nMergePageIndex+1) * fSpaceX;
					param->y_offset = 0.0;
					param->rotate_radians = 0.0;	//0
				}
				else /*if (paper_orientation==DMORIENT_LANDSCAPE && page_orientation==DMORIENT_LANDSCAPE)*/
				{
					fPageWidthAfter = paper_h;
					fPageHeightAfter = paper_w / 2;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - 2 * fRealPageHeightAfter;
					fLeftPointY = paper_h - fRealPageWidthAfter;
					fSpaceX = fLeftPointX / 3;
					fSpaceY = fLeftPointY / 2;
					param->x_offset = (nMergePageIndex + 1)*(fRealPageHeightAfter + fSpaceX);
					param->y_offset = 0.0;
					param->rotate_radians = M_PI_2 * 3;	//270
				}
			}
			break;
		case 4:	//四合一
			{
				if (paper_orientation == DMORIENT_PORTRAIT && page_orientation == DMORIENT_PORTRAIT)
				{
					fPageWidthAfter = paper_w / 2;
					fPageHeightAfter = paper_h / 2;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - 2 * fRealPageWidthAfter;
					fLeftPointY = paper_h - 2 * fRealPageHeightAfter;
					fSpaceX = fLeftPointX / 3;
					fSpaceY = fLeftPointY / 3;
					param->x_offset = nMergePageIndex %2 == 0 ? fSpaceX : (fRealPageWidthAfter + 2* fSpaceX);
					param->y_offset = nMergePageIndex < 2 ? (fRealPageHeightAfter + 2 * fSpaceY): fSpaceY;
					param->rotate_radians = 0;//0
				}
				else if (paper_orientation == DMORIENT_PORTRAIT && page_orientation == DMORIENT_LANDSCAPE)
				{
					fPageWidthAfter = paper_h / 2;
					fPageHeightAfter = paper_w / 2;

					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - 2 * fRealPageHeightAfter;
					fLeftPointY = paper_h - 2 * fRealPageWidthAfter;
					fSpaceX = fLeftPointX / 3;
					fSpaceY = fLeftPointY / 3;
					param->x_offset = nMergePageIndex % 2 == 0 ? fRealPageHeightAfter + fSpaceX : 2 * fRealPageHeightAfter + fSpaceX;
					param->y_offset = nMergePageIndex < 2 ? (fRealPageWidthAfter + 2 * fSpaceY) : fSpaceY;
					param->rotate_radians = M_PI_2 * 3;
				}
				else if (paper_orientation == DMORIENT_LANDSCAPE && page_orientation == DMORIENT_PORTRAIT)
				{
					fPageWidthAfter = paper_h / 2;
					fPageHeightAfter = paper_w / 2;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - 2 * fRealPageHeightAfter;
					fLeftPointY = paper_h - 2 * fRealPageWidthAfter;
					fSpaceX = fLeftPointX / 3;
					fSpaceY = fLeftPointY / 3;
					param->x_offset = nMergePageIndex < 2  ? (fRealPageHeightAfter + fSpaceX) : (2 * fPageHeightAfter + 2*fScaleX);
					param->y_offset = nMergePageIndex % 2 == 0 ? fSpaceY :(fRealPageWidthAfter + 2 * fSpaceY);
					param->rotate_radians = M_PI_2 * 3; //270
				}
				else /*if (paper_orientation==DMORIENT_LANDSCAPE && page_orientation==DMORIENT_LANDSCAPE)*/
				{
					fPageWidthAfter = paper_w / 2;
					fPageHeightAfter = paper_h / 2;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - 2 * fRealPageWidthAfter;
					fLeftPointY = paper_h - 2 * fRealPageHeightAfter;
					fSpaceX = fLeftPointX / 3;
					fSpaceY = fLeftPointY / 3;
					param->x_offset = nMergePageIndex % 2 == 0 ? fSpaceX : fRealPageWidthAfter;
					param->y_offset = nMergePageIndex < 2 ? fPageHeightAfter + 2*fSpaceY : fSpaceY;
					param->rotate_radians = 0;//0
				}
			}
			break;
		case 6:	//六合一
			{
				if (paper_orientation == DMORIENT_PORTRAIT && page_orientation == DMORIENT_PORTRAIT)
				{
					fPageWidthAfter = paper_h / 3;
					fPageHeightAfter = paper_w / 2;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - 2 * fRealPageHeightAfter;
					fLeftPointY = paper_h - 3 * fRealPageWidthAfter;
					fSpaceX = fLeftPointX / 3;
					fSpaceY = fLeftPointY / 4;
					param->x_offset = nMergePageIndex < 3 ? (fRealPageHeightAfter + fSpaceX) : 2* fRealPageHeightAfter + fSpaceX;
					param->y_offset = nMergePageIndex % 3 * fRealPageWidthAfter + (nMergePageIndex % 3 + 1)*fSpaceY;
					param->rotate_radians = M_PI_2*3;//270
				}
				else if (paper_orientation == DMORIENT_PORTRAIT && page_orientation == DMORIENT_LANDSCAPE)
				{
					fPageWidthAfter = paper_w / 2;
					fPageHeightAfter = paper_h / 3;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - 2 * fRealPageWidthAfter;
					fLeftPointY = paper_h - 3 * fRealPageHeightAfter;
					fSpaceX = fLeftPointX / 3;
					fSpaceY = fLeftPointY / 4;
					param->x_offset = nMergePageIndex % 2 == 0 ? fSpaceX :  fRealPageWidthAfter + 2 * fSpaceX;
					param->y_offset = (5- nMergePageIndex) / 2 * (fRealPageHeightAfter + fSpaceY) + fSpaceY;
					param->rotate_radians = 0;

				}
				else if (paper_orientation == DMORIENT_LANDSCAPE && page_orientation == DMORIENT_PORTRAIT)
				{
					fPageWidthAfter = paper_w / 3;
					fPageHeightAfter = paper_h / 2;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - 3 * fRealPageWidthAfter;
					fLeftPointY = paper_h - 2 * fRealPageHeightAfter;
					fSpaceX = fLeftPointX / 4;
					fSpaceY = fLeftPointY / 3;
					param->x_offset = (nMergePageIndex % 3) * (fRealPageWidthAfter + fSpaceX) + fSpaceX;
					param->y_offset = nMergePageIndex < 3 ? (fRealPageHeightAfter + 2 * fSpaceY) : fSpaceY;
					param->rotate_radians = 0;

				}
				else /*if (paper_orientation==DMORIENT_LANDSCAPE && page_orientation==DMORIENT_LANDSCAPE)*/
				{
					fPageWidthAfter = paper_h / 2;
					fPageHeightAfter = paper_w / 3;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - 3 * fRealPageHeightAfter;
					fLeftPointY = paper_h - 2 * fRealPageWidthAfter;
					fSpaceX = fLeftPointX / 4;
					fSpaceY = fLeftPointY / 3;
					param->x_offset = (3 - (5 - nMergePageIndex) / 2) * (fRealPageHeightAfter + fSpaceX);
					param->y_offset = nMergePageIndex%2 == 0 ? fSpaceY : fRealPageWidthAfter + fSpaceY;
					param->rotate_radians = M_PI_2*3;
				}
			}
			break;
		case 8:	//八合一
			{
				if (paper_orientation == DMORIENT_PORTRAIT && page_orientation == DMORIENT_PORTRAIT)
				{
					fPageWidthAfter = paper_h / 4;
					fPageHeightAfter = paper_w / 2;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - 2 * fRealPageHeightAfter;
					fLeftPointY = paper_h - 4 * fRealPageWidthAfter;
					fSpaceX = fLeftPointX / 3;
					fSpaceY = fLeftPointY / 5;
					param->x_offset = nMergePageIndex < 4 ? fRealPageHeightAfter + fSpaceX : 2 * (fRealPageHeightAfter + fSpaceX);
					param->y_offset = nMergePageIndex % 4 * (fRealPageWidthAfter + fSpaceY);
					param->rotate_radians = M_PI_2 * 3;
				}
				else if (paper_orientation == DMORIENT_PORTRAIT && page_orientation == DMORIENT_LANDSCAPE)
				{
					fPageWidthAfter = paper_w / 2;
					fPageHeightAfter = paper_h / 4;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - 2 * fRealPageWidthAfter;
					fLeftPointY = paper_h - 4 * fRealPageHeightAfter;
					fSpaceX = fLeftPointX / 3;
					fSpaceY = fLeftPointY / 5;
					param->x_offset = nMergePageIndex%2 == 0 ? fSpaceX : fRealPageWidthAfter + 2* fSpaceX;
					param->y_offset = (7-nMergePageIndex)/2*(fRealPageHeightAfter + fSpaceY) + fSpaceY;
					param->rotate_radians = 0;
				}
				else if (paper_orientation == DMORIENT_LANDSCAPE && page_orientation == DMORIENT_PORTRAIT)
				{
					fPageWidthAfter = paper_w / 4;
					fPageHeightAfter = paper_h / 2;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - 4 * fRealPageWidthAfter;
					fLeftPointY = paper_h - 2 * fRealPageHeightAfter;
					fSpaceX = fLeftPointX / 5;
					fSpaceY = fLeftPointY / 3;
					param->x_offset = nMergePageIndex % 4 * (fRealPageWidthAfter + fSpaceX);
					param->y_offset = nMergePageIndex < 4 ? fRealPageHeightAfter + 2*fSpaceY : fSpaceY;
					param->rotate_radians = 0;
				}
				else /*if (paper_orientation==DMORIENT_LANDSCAPE && page_orientation==DMORIENT_LANDSCAPE)*/
				{
					fPageWidthAfter = paper_h / 2;
					fPageHeightAfter = paper_w / 4;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - 4 * fRealPageHeightAfter;
					fLeftPointY = paper_h - 2 * fRealPageWidthAfter;
					fSpaceX = fLeftPointX / 5;
					fSpaceY = fLeftPointY / 3;
					param->x_offset = (4 - (7 - nMergePageIndex) / 2) * (fRealPageHeightAfter + fSpaceX);
					param->y_offset = nMergePageIndex%2 == 0 ? fSpaceY : fRealPageWidthAfter + 2*fSpaceY;
					param->rotate_radians = M_PI_2 * 3;
				}
			}
			break;
		case 9:	//九合一
			{
				if (paper_orientation == DMORIENT_PORTRAIT && page_orientation == DMORIENT_PORTRAIT)
				{
					fPageWidthAfter = paper_w / 3;
					fPageHeightAfter = paper_h / 3;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - 3 * fRealPageWidthAfter;
					fLeftPointY = paper_h - 3 * fRealPageHeightAfter;
					fSpaceX = fLeftPointX / 4;
					fSpaceY = fLeftPointY / 4;
					param->x_offset = nMergePageIndex%3*(fRealPageWidthAfter + fSpaceX)+fSpaceX;
					param->y_offset = (8 - nMergePageIndex)/3 * (fRealPageHeightAfter + fSpaceY) + fSpaceY;
					param->rotate_radians = 0;
				}
				else if (paper_orientation == DMORIENT_PORTRAIT && page_orientation == DMORIENT_LANDSCAPE)
				{
					fPageWidthAfter = paper_h / 3;
					fPageHeightAfter = paper_w / 3;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;

					fLeftPointX = paper_w - 3 * fRealPageHeightAfter;
					fLeftPointY = paper_h - 3 * fRealPageWidthAfter;
					fSpaceX = fLeftPointX / 4;
					fSpaceY = fLeftPointY / 4;
					param->x_offset = (nMergePageIndex / 3 + 1) * (fRealPageHeightAfter + fSpaceX);
					param->y_offset = nMergePageIndex%3 * (fRealPageWidthAfter + fScaleY) + fScaleY;
					param->rotate_radians = M_PI_2*3;
				}
				else if (paper_orientation == DMORIENT_LANDSCAPE && page_orientation == DMORIENT_PORTRAIT)
				{

					fPageWidthAfter = paper_h / 3;
					fPageHeightAfter = paper_w / 3;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - 3 * fRealPageHeightAfter;
					fLeftPointY = paper_h - 3 * fRealPageWidthAfter;
					fSpaceX = fLeftPointX / 4;
					fSpaceY = fLeftPointY / 4;
					param->x_offset = (nMergePageIndex / 3 + 1) * (fRealPageHeightAfter + fSpaceX);
					param->y_offset = nMergePageIndex % 3 * (fRealPageWidthAfter + fScaleY) + fScaleY;
					param->rotate_radians = M_PI_2 * 3;
				}
				else /*if (paper_orientation==DMORIENT_LANDSCAPE && page_orientation==DMORIENT_LANDSCAPE)*/
				{
					fPageWidthAfter = paper_w / 3;
					fPageHeightAfter = paper_h / 3;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - 3 * fRealPageWidthAfter;
					fLeftPointY = paper_h - 3 * fRealPageHeightAfter;
					fSpaceX = fLeftPointX / 4;
					fSpaceY = fLeftPointY / 4;
					param->x_offset = (nMergePageIndex % 3) * (fRealPageWidthAfter + fSpaceX) + fSpaceX;
					param->y_offset = (2 - nMergePageIndex / 3) * (fRealPageHeightAfter + fScaleY) + fScaleY;
					param->rotate_radians = 0;
				}
			}
			break;
		case 16:	//16合一
			{
				if (paper_orientation == DMORIENT_PORTRAIT && page_orientation == DMORIENT_PORTRAIT)
				{
					fPageWidthAfter = paper_w / 4;
					fPageHeightAfter = paper_h / 4;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - 4 * fRealPageWidthAfter;
					fLeftPointY = paper_h - 4 * fRealPageHeightAfter;
					fSpaceX = fLeftPointX / 5;
					fSpaceY = fLeftPointY / 5;
					param->x_offset = nMergePageIndex % 4 * (fRealPageWidthAfter + fSpaceX) + fSpaceX;
					param->y_offset = (15 - nMergePageIndex) / 4 * (fRealPageHeightAfter + fSpaceY) + fSpaceY;
					param->rotate_radians = 0;
				}
				else if (paper_orientation == DMORIENT_PORTRAIT && page_orientation == DMORIENT_LANDSCAPE)
				{
					fPageWidthAfter = paper_h / 4;
					fPageHeightAfter = paper_w / 4;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - 4 * fRealPageHeightAfter;
					fLeftPointY = paper_h - 4 * fRealPageWidthAfter;
					fSpaceX = fLeftPointX / 5;
					fSpaceY = fLeftPointY / 5;
					param->x_offset = (nMergePageIndex / 4 + 1) * (fRealPageHeightAfter + fSpaceX);
					param->y_offset = nMergePageIndex % 4 * (fRealPageWidthAfter + fScaleY) + fScaleY;
					param->rotate_radians = M_PI_2 * 3;
				}
				else if (paper_orientation == DMORIENT_LANDSCAPE && page_orientation == DMORIENT_PORTRAIT)
				{

					fPageWidthAfter = paper_h / 4;
					fPageHeightAfter = paper_w / 4;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - 4 * fRealPageHeightAfter;
					fLeftPointY = paper_h - 4 * fRealPageWidthAfter;	
					fSpaceX = fLeftPointX / 5;
					fSpaceY = fLeftPointY / 5;				
					param->x_offset = (nMergePageIndex / 4 + 1) * (fRealPageHeightAfter + fSpaceX);
					param->y_offset = nMergePageIndex % 4 * (fRealPageWidthAfter + fScaleY) + fScaleY;
					param->rotate_radians = M_PI_2 * 3;
				}
				else /*if (paper_orientation==DMORIENT_LANDSCAPE && page_orientation==DMORIENT_LANDSCAPE)*/
				{
					fPageWidthAfter = paper_w / 4;
					fPageHeightAfter = paper_h / 4;
					fScaleX = fPageWidthAfter / page_w;
					fScaleY = fPageHeightAfter / page_h;
					param->scale = fScaleX < fScaleY ? fScaleX : fScaleY;
					fRealPageWidthAfter = page_w*param->scale;
					fRealPageHeightAfter = page_h*param->scale;
					fLeftPointX = paper_w - 4 * fRealPageWidthAfter;
					fLeftPointY = paper_h - 4 * fRealPageHeightAfter;
					fSpaceX = fLeftPointX / 5;
					fSpaceY = fLeftPointY / 5;
					param->x_offset = (nMergePageIndex % 4) * (fRealPageWidthAfter + fSpaceX) + fSpaceX;
					param->y_offset = (3 - nMergePageIndex / 4) * (fRealPageHeightAfter + fScaleY) + fScaleY;
					param->rotate_radians = 0;
				}
			}
			break;
		default:
			{
				//WriteFileLog("!!getAllPageInOneParam,not support AllPageInOneParam,nPagesPerPaper=%d", nPagesPerPaper);
				param->x_offset = 0.0;
				param->y_offset = 0.0;
				param->rotate_radians = 0.0;
				param->scale = 1.0;
			}
			break;

		}

// 		WriteFileLog("getAllPageInOneParam,nCurrentPage=%d,paper_w=%f,paper_h=%f,fPageWidthAfter=%f,fPageHeightAfter=%f,rotate_radians=%f,x_offset=%f,y_offset=%f,scale=%f"
// 			, nCurrentPage, paper_w, paper_h, fPageWidthAfter,fPageHeightAfter, param->rotate_radians, param->x_offset, param->y_offset, param->scale);
	}
}

BOOL CPdfTronPrivate::Pdf2EmbeddedFontPdf(const std::string sOutPdfPath,bool bDelOri)
{
	WriteFileLog("CPdfTronPrivate::Pdf2EmbeddedFontPdf,1,sOutPdfPath=%s",sOutPdfPath.c_str());
	if (IsPdfA() || !m_pDoc)
	{
		WriteFileLog("!!CPdfTronPrivate::Pdf2EmbeddedFontPdf,is pdfa,sOutPdfPath=%s,m_pDoc=%x", sOutPdfPath.c_str(), m_pDoc);
		return FALSE;
	}
	BOOL bRet = FALSE;
	try
	{
		if (m_pDoc->IsEncrypted())
		{
			m_pDoc->RemoveSecurity();
		}
		std::string sPath = sOutPdfPath;
		replace_str(sPath, "\\", "/");
		bool bReplaceFont = false;
		bool bNeedOptimize = false;
#if 1
		int nIdx = 0;
		ElementWriter writer;	// ElementWriter is used to write Elements to the page	
		ElementReader reader;
		XObjSet visited;
		
		map<std::string,int> oFontNameMap;
		WriteFileLog("CPdfTronPrivate::Pdf2EmbeddedFontPdf,2,sOutPdfPath=%s",sOutPdfPath.c_str());

		for (PageIterator itr = m_pDoc->GetPageIterator(); itr.HasNext(); itr.Next())
		{
			printf("page[%d]\n", ++nIdx);
			Page page = itr.Current();
			Obj objpage = page.GetContents();
			//printf("====1,objpage=0x%x\n",objpage);
			if (objpage)
			{
				Obj::Type nObjType = objpage.GetType();
				//printf("==========0,nObjType=%d\n",nObjType);
				if (nObjType == Obj::Type::e_dict) //e_dict类型的页面会抛出异常:Bad page mp_contents->IsArray() == true
				{
					continue;
				}
			}
			visited.insert(page.GetSDFObj().GetObjNum());
			reader.Begin(page);
			//writer.Begin(page, ElementWriter::e_replacement, false, true, page.GetResourceDict());
			writer.Begin(page, ElementWriter::e_replacement, false, true);
			ProcessElements(reader, writer, visited,&oFontNameMap);
			writer.End();
			reader.End();
		}
		WriteFileLog("CPdfTronPrivate::Pdf2EmbeddedFontPdf,3,sOutPdfPath=%s",sOutPdfPath.c_str());
		printf("开始遍历obj对象\n");
#if 0
		{
			map<std::string,int>::iterator it = oFontNameMap.begin();
			for (;it != oFontNameMap.end();it++)
			{
				std::string sFontName = it->first;
				printf("=========遍历文本字体,sFontName=%s\n",sFontName.c_str());
			}
		}
#endif

		SDFDoc& cos_doc = m_pDoc->GetSDFDoc();
		int num_objs = cos_doc.XRefSize();
		for (int i = 1; i < num_objs; ++i)
		{
			Obj obj0 = cos_doc.GetObj(i);
			if (obj0 != NULL && !obj0.IsFree() && (obj0.IsDict() || obj0.IsStream()))
			{
				DictIterator itr = obj0.Find("Type");
				if (!itr.HasNext() ||
					!itr.Value().IsName() ||
					strcmp(itr.Value().GetName(), "Font")) continue;

				Font fontold = Font(obj0);
				std::string sFontOldName = fontold.GetName();
				//printf("fontname=%s,isEmbedded=%d,type=%d\n", fontold.GetName(), fontold.IsEmbedded(), fontold.GetType());
				if (!fontold.IsEmbedded())
				{
					map<std::string,int>::iterator it = oFontNameMap.find(sFontOldName);
					//文本未用到的字体，需要设置优化
					if (it == oFontNameMap.end())
					{
						printf("=======0,非内嵌字体,文本未用到,FontName=%s,FontType=%d\n",fontold.GetName(),fontold.GetType());
						bNeedOptimize = true;
						continue;
					}
					printf("=======1,非内嵌字体,字体类型(4)将被处理,FontName=%s,FontType=%d\n",fontold.GetName(),fontold.GetType());

					if (1)//fontold.GetType() == Font::e_Type0  //|| fontold.GetType() == Font::e_Type1
					{
						printf("=======1.1,字体类类型Type0,FontName=%s,\n",fontold.GetName());
						wstring wsZhName;
						wstring wsEnName;
						wstring wsFontPath;
						Font fontNew;
						if (GetSysFontNameInfoByName(wsZhName, wsEnName, MultiByteToUnicode(fontold.GetName())))//系统中存在的字体
						{
							//系统中存在的字体替换进pdf
							//wprintf(L"============3,wsEnName=%s,wsZhName=%s\n", wsEnName.c_str(), wsZhName.c_str());
							if (!GetSysFontPathByName(wsFontPath, wsEnName))//根据英文名称查路径
							{
								WriteFileLog("##CPdfTronPrivate::Pdf2EmbeddedFontPdf,GetSysFontPathByName,fail,wsEnName=%s", UnicodeToMultiByte(wsEnName.c_str()).c_str());
								if (!GetSysFontPathByName(wsFontPath, wsZhName))//根据中文名称查路径
								{
									WriteFileLog("##CPdfTronPrivate::Pdf2EmbeddedFontPdf,GetSysFontPathByName,fail,wsEnName=%s", UnicodeToMultiByte(wsEnName.c_str()).c_str());
								}
							}

							if (!PathFileExistsW(wsFontPath.c_str()))
							{
								wsFontPath = L"C:/Windows/Fonts/simhei.ttf";
							}
							//操作系统存在的字体嵌入pdf中
							fontNew = Font::CreateCIDTrueTypeFont(m_pDoc->GetSDFDoc(), UString(wsFontPath), true, false);
							printf("=======1.2,系统存在此字体,创建内嵌字体\n");
						}
						else
						{
							//系统中不存在的字体用现有字体替换
							printf("=======1.3,fontold name=%s not find\n", fontold.GetName());
							if (strstr(fontold.GetName(), "黑") > 0)
							{
								fontNew = Font::CreateCIDTrueTypeFont(m_pDoc->GetSDFDoc(), UString("C:/Windows/Fonts/simhei.ttf"), true, false);
								printf("use simhei.ttf\n");
							}
							else if (strstr(fontold.GetName(), "宋") > 0)
							{
								fontNew = Font::CreateCIDTrueTypeFont(m_pDoc->GetSDFDoc(), UString("C:/Windows/Fonts/simsun.ttc"), true, false);
								printf("use simsun.ttc\n");
							}
							else if (strstr(fontold.GetName(), "楷") > 0)
							{
								fontNew = Font::CreateCIDTrueTypeFont(m_pDoc->GetSDFDoc(), UString("C:/Windows/Fonts/simkai.ttf"), true, false);
								printf("use simkai.ttf\n");
							}
							else if (strstr(fontold.GetName(), "隶") > 0)
							{
								fontNew = Font::CreateCIDTrueTypeFont(m_pDoc->GetSDFDoc(), UString("C:/Windows/Fonts/STLITI.TTF"), true, false);
								printf("use STLITI.ttf\n");
							}
							else if (strstr(fontold.GetName(), "ArialMT") > 0 || strstr(fontold.GetName(), "Helvetica") > 0)
							{
								//fontNew = Font::CreateCIDTrueTypeFont(m_pDoc->GetSDFDoc(), UString("C:/Windows/Fonts/Arial.TTF"), true, false);
								fontNew = Font::CreateCIDTrueTypeFont(m_pDoc->GetSDFDoc(), UString("C:/Windows/Fonts/Arial.TTF"), true, false);
								printf("use Arial.TTF\n");
							}
							else
							{
								fontNew = Font::CreateCIDTrueTypeFont(m_pDoc->GetSDFDoc(), UString("C:/Windows/Fonts/simhei.ttf"), true, false);
								printf("default use simhei.ttf\n");
							}
						}

						Obj new_font_obj = fontNew.GetSDFObj();
						Obj objTmp = m_pDoc->GetSDFDoc().ImportObj(new_font_obj, true);
						cos_doc.Swap(objTmp.GetObjNum(), obj0.GetObjNum());
						bReplaceFont = true;
						bNeedOptimize = true;
						

					}
					else
					{

					}
				}
				else
				{
					printf("=======2,内嵌字体跳过不做处理,FontName=%s,FontType=%d\n",fontold.GetName(),fontold.GetType());
				}
			}

		}
#endif
		WriteFileLog("CPdfTronPrivate::Pdf2EmbeddedFontPdf,4,sOutPdfPath=%s",sOutPdfPath.c_str());
		if (bReplaceFont)
		{
			printf("=======end,1,该文件发生过字体替换\n");
		}
		else
		{
			printf("=======end,1,该文件未发生过字体替换\n");
		}
		if (bNeedOptimize)
		{
			printf("=======end,2,该文件需要优化处理\n");
		}
		else
		{
			printf("=======end,2,该文件不需要优化处理\n");
		}

		if (bNeedOptimize)
		{
#if 1
			Optimizer::TextSettings text_settings;
			text_settings.EmbedFonts(true);
			text_settings.SubsetFonts(true);


			Optimizer::OptimizerSettings opt_settings;
			opt_settings.SetTextSettings(text_settings);


			// use the same settings for both color and grayscale images
			Optimizer::Optimize(*m_pDoc, opt_settings);
#endif
		}


		m_pDoc->Save(sPath, SDFDoc::e_remove_unused, 0);
		bRet = TRUE;
	}
	catch (pdftron::Common::Exception& e)
	{
		bRet = FALSE;
		printf("!!CPdfTronHelper::Pdf2EmbeddedFontPdf,fail,errmsg=%s\n", e.ToString().c_str());
		WriteFileLog("!!CPdfTronHelper::Pdf2EmbeddedFontPdf,fail,errmsg=%s", e.ToString().c_str());
	}
	if (bDelOri)
	{
		::DeleteFileA(m_sPdfPath.c_str());
	}
	WriteFileLog("CPdfTronPrivate::Pdf2EmbeddedFontPdf,10,end,sOutPdfPath=%s",sOutPdfPath.c_str());
	
	return TRUE;
}

BOOL CPdfTronPrivate::PdfOptimize(const std::string sOutPdfPath,bool bDelOri)
{
	if (IsPdfA() || !m_pDoc)
	{
		WriteFileLog("!!CPdfTronPrivate::Pdf2EmbeddedFontPdf,is pdfa,sOutPdfPath=%s,m_pDoc=%x", sOutPdfPath.c_str(), m_pDoc);
		return FALSE;
	}
	BOOL bRet = FALSE;
	try
	{
		if (m_pDoc->IsEncrypted())
		{
			m_pDoc->RemoveSecurity();
		}
		std::string sPath = sOutPdfPath;
		replace_str(sPath, "\\", "/");
		Optimizer::TextSettings text_settings;
		text_settings.EmbedFonts(true);
		text_settings.SubsetFonts(true);


		Optimizer::OptimizerSettings opt_settings;
		opt_settings.SetTextSettings(text_settings);
		// use the same settings for both color and grayscale images
		Optimizer::Optimize(*m_pDoc, opt_settings);
		m_pDoc->Save(sPath, SDFDoc::e_remove_unused, 0);
	}
	catch (pdftron::Common::Exception& e)
	{
		bRet = FALSE;
		printf("!!CPdfTronHelper::Optimize,fail,errmsg=%s\n", e.ToString().c_str());
		WriteFileLog("!!CPdfTronHelper::Optimize,fail,errmsg=%s", e.ToString().c_str());
	}
	if (bDelOri)
	{
		::DeleteFileA(m_sPdfPath.c_str());
	}
	return bRet;
}

BOOL CPdfTronPrivate::PdfAllInOne(const std::string sOutPdfPath,int nFrom,int nTo,int nPagesPerPaper,DWORD dwPaperSize,WORD nOrientation)//多合一
{
	//WriteFileLog("CPdfTronPrivate::PdfAllInOne,1,sInPdfPath=%s",sInPdfPath);
	if (!m_pDoc)
	{
		WriteFileLog("!!CPdfTronPrivate::PdfAllInOne,pdfdoc is null");
		return FALSE;
	}
	BOOL bRet = FALSE;
	try
	{
		vector<Page> import_pages; 
		for (PageIterator itr=m_pDoc->GetPageIterator(); itr.HasNext(); itr.Next())
		{
			import_pages.push_back(itr.Current());
		}

		PDFDoc new_doc;
		vector<Page> imported_pages = new_doc.ImportPages(import_pages);

		double fPaperWidth = 0.0;
		double fPaperHeight = 0.0;
		GetPaperSize(dwPaperSize,nOrientation,fPaperWidth,fPaperHeight);
		//定义纸张尺寸
		Rect media_box(0, 0, fPaperWidth, fPaperHeight);

		ElementBuilder builder;
		ElementWriter  writer;
		int nAllPage = imported_pages.size();//页数
		Page new_page;
		int nCalPageIndex = 0;//累计添加到新页面的原页面数
		for (int i=0; i < nAllPage; ++i)
		{
			if (i < nFrom || i > nTo)
			{
				continue;
			}
			bool bNeedCratePage = nCalPageIndex%nPagesPerPaper == 0 ? true: false;
			if (bNeedCratePage)
			{
				new_page = new_doc.PageCreate(media_box);
			}

			writer.Begin(new_page);

			// Place the first page
			Page src_page = imported_pages[i];
			Element element = builder.CreateForm(src_page);
			double fPageWidth = src_page.GetPageWidth();
			double fPageHeight = src_page.GetPageHeight();

			AllPageInOneParam oParam;
			getAllPageInOneParam(nPagesPerPaper,nCalPageIndex, fPageWidth, fPageHeight, fPaperWidth, fPaperHeight,&oParam);	
			//缩放矩阵
			Eigen::Matrix<double, 2, 2> oScaleMatrix;
			oScaleMatrix << oParam.scale, 0, 0, oParam.scale;
			//旋转矩阵
			Eigen::Matrix<double, 2, 2> oRotateMatrix;
			oRotateMatrix << cos(oParam.rotate_radians), -sin(oParam.rotate_radians), sin(oParam.rotate_radians), cos(oParam.rotate_radians);
			//变换矩阵
			Eigen::Matrix<double, 2, 2> odd = oScaleMatrix*oRotateMatrix;
			element.GetGState().SetTransform(odd(0, 0), odd(0, 1), odd(1, 0), odd(1, 1), oParam.x_offset, oParam.y_offset);
			writer.WritePlacedElement(element);
			writer.End();
			if (bNeedCratePage)
			{
				new_doc.PagePushBack(new_page);
			}
			nCalPageIndex++;
			

		}
		new_doc.Save(sOutPdfPath.c_str(), SDFDoc::e_linearized, 0);
		bRet = TRUE;

	}
	catch (pdftron::Common::Exception& e)
	{
		bRet = FALSE;
		WriteFileLog("!!CPdfTronHelper::PdfAllInOne,fail,errmsg=%s", e.ToString().c_str());
	}
	return bRet;
}

void CPdfTronPrivate::GetPaperSize(WORD wPaperSize,WORD nOrientation,double& fPaperWidth,double& fPaperHeight)
{
	/*
	72points/inch
	*/
	if (wPaperSize == DMPAPER_A4)
	{//210x297 8.268x11.693
		fPaperWidth = 595.30;
		fPaperHeight = 841.90;
	}
	else if (wPaperSize == DMPAPER_A3)
	{//297x420 11.693x16.535
		fPaperWidth = 841.90;
		fPaperHeight = 1190.52;
	}
	else if (wPaperSize == DMPAPER_A5)
	{//148x210 5.827x8.268
		fPaperWidth = 419.544;
		fPaperHeight = 595.296;
	}
	else if (wPaperSize == DMPAPER_B4)
	{//250x353 9.843x13.898
		fPaperWidth = 708.696;
		fPaperHeight = 1000.656;
	}
	else if (wPaperSize == DMPAPER_B5)
	{//176x250 6.929x9.843
		fPaperWidth = 498.888;
		fPaperHeight = 708.696;
	}

	if (nOrientation == DMORIENT_LANDSCAPE)
	{
		double fTmp = fPaperWidth;
		fPaperWidth = fPaperHeight;
		fPaperHeight = fTmp;
	}
}

void CPdfTronPrivate::replace_str(string& str, const string& to_replaced, const string& newchars)
{
	for (string::size_type pos(0); pos != string::npos; pos += newchars.length())
	{
		pos = str.find(to_replaced, pos);
		if (pos != string::npos)
			str.replace(pos, to_replaced.length(), newchars);
		else
			break;
	}
}

void CPdfTronPrivate::replace_wstr(std::wstring& str, const std::wstring& to_replaced, const std::wstring& newchars)
{
	for (wstring::size_type pos(0); pos != wstring::npos; pos += newchars.length())
	{
		pos = str.find(to_replaced, pos);
		if (pos != string::npos)
			str.replace(pos, to_replaced.length(), newchars);
		else
			break;
	}
}

