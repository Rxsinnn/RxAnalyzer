#include <Windows.h>
#include <fstream>
#include <sstream>
#include <string>
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")
#include <shellapi.h>
#pragma comment(lib, "Shell32.lib")
#include <vector>

LRESULT CALLBACK WinProcDragAndDrop(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK WinProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
HFONT RxCreateSegoe(int size);

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR pCmdLine, int nCmdShow)
{
	const wchar_t CLASS_NAME[] = L"RxDragAndDropClass";

	WNDCLASS wc = {};
	wc.lpfnWndProc = WinProcDragAndDrop;
	wc.hInstance = hInstance;
	wc.lpszClassName = CLASS_NAME;

	RegisterClassW(&wc);

	HWND dragAndDrop = CreateWindowExW(
		0,
		CLASS_NAME,
		L"RxAnalyzer - Drop file to analyze",
		WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
		CW_USEDEFAULT, CW_USEDEFAULT, 700, 500,
		NULL, NULL,
		hInstance,
		NULL
	);

	if (!dragAndDrop)
		return 1;

	MSG msg = {};

	while (GetMessageW(&msg, NULL, 0, 0))
	{
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}

	return 0;
}

//Drag and drop window

LRESULT CALLBACK WinProcDragAndDrop(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	static HBRUSH bBrush;
	static HDROP drop;

	switch (uMsg)
	{
		case WM_DESTROY:
			DeleteObject(bBrush);
			DragFinish(drop);
			PostQuitMessage(0);
			return 0;

		case WM_CREATE:
		{
			RECT rect;
			GetClientRect(hwnd, &rect);

			HFONT segoe25 = RxCreateSegoe(25);

			COLORREF color = RGB(40, 41, 43);

			bBrush = CreateSolidBrush(RGB(40, 41, 43));

			BOOL dark = TRUE;
			DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));

			HWND dragAndDropText = CreateWindowW(
				L"STATIC",
				L"Drag and drop the file you want to analyze",
				WS_CHILD | WS_VISIBLE | SS_CENTER,
				0, 0, 400, 50,
				hwnd,
				reinterpret_cast<HMENU>(1),
				NULL,
				NULL
			);

			int dragAndDropTextX = (rect.right - 400) / 2;
			int dragAndDropTextY = (rect.bottom - 50) / 2;
			MoveWindow(dragAndDropText, dragAndDropTextX, dragAndDropTextY, 400, 50, TRUE);
			SendMessageW(GetDlgItem(hwnd, 1), WM_SETFONT, reinterpret_cast<WPARAM>(segoe25), TRUE);

			ShowWindow(hwnd, TRUE);

			DragAcceptFiles(hwnd, TRUE);

			return 0;
		}

		case WM_PAINT:
		{
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hwnd, &ps);

			FillRect(hdc, &ps.rcPaint, bBrush);

			EndPaint(hwnd, &ps);
			return 0;
		}

		case WM_CTLCOLORSTATIC:
		{
			HDC hdc = reinterpret_cast<HDC>(wParam);

			SetBkMode(hdc, TRANSPARENT);
			SetTextColor(hdc, RGB(255, 255, 255));

			return reinterpret_cast<INT_PTR>(GetStockObject(NULL_BRUSH));
		}

		case WM_DROPFILES:
		{
			HDROP drop = reinterpret_cast<HDROP>(wParam);

			wchar_t path[MAX_PATH];
			DragQueryFileW(drop, 0, path, MAX_PATH);
			wchar_t* pPath = _wcsdup(path);

			const wchar_t CLASS_NAME[] = L"RxClass";

			WNDCLASS wc = {};
			wc.lpfnWndProc = WinProc;
			wc.hInstance = NULL;
			wc.lpszClassName = CLASS_NAME;

			RegisterClass(&wc);

			HWND newHwnd = CreateWindowExW(
				0,
				CLASS_NAME,
				L"RxAnalyzer",
				WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
				CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
				NULL, NULL,
				NULL,
				pPath
			);

			if (!newHwnd)
				return 1;

			ShowWindow(hwnd, FALSE);

			return 0;
		}
	}

	return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

//Main window

LRESULT CALLBACK WinProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	static HBRUSH bBrush;
	static wchar_t* path;

	switch (uMsg)
	{
		case WM_DESTROY:
			DeleteObject(bBrush);
			free(path);
			PostQuitMessage(0);
			return 0;

		case WM_CREATE:
		{
			RECT rect;
			GetClientRect(hwnd, &rect);

			HFONT segoe15 = RxCreateSegoe(15);
			HFONT segoe20 = RxCreateSegoe(20);

			COLORREF color = RGB(40, 41, 43);

			bBrush = CreateSolidBrush(RGB(40, 41, 43));

			BOOL dark = TRUE;
			DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));

			path = reinterpret_cast<wchar_t*>(reinterpret_cast<CREATESTRUCT*>(lParam)->lpCreateParams);

			std::wstring wpath(path);
			std::string spath(wpath.begin(), wpath.end());

			std::ifstream file(spath, std::ios::binary);

			if (!file)
			{
				MessageBoxW(NULL, L"Error", L"Error opening file", 1);
				return 1;
			}

			HWND pathText = CreateWindowW(
				L"STATIC",
				wpath.c_str(),
				WS_CHILD | WS_VISIBLE | SS_CENTER,
				0, 0, 1000, 15,
				hwnd,
				reinterpret_cast<HMENU>(1),
				NULL,
				NULL
			);

			int pathTextX = (rect.right - 1000) / 2;
			MoveWindow(pathText, pathTextX, 0, 1000, 15, TRUE);
			SendMessageW(GetDlgItem(hwnd, 1), WM_SETFONT, reinterpret_cast<WPARAM>(segoe15), NULL);

			HWND MZText = CreateWindowW(
				L"STATIC",
				L"MZ: ",
				WS_CHILD | WS_VISIBLE,
				0, 0, 100, 20,
				hwnd,
				reinterpret_cast<HMENU>(2),
				NULL,
				NULL
			);

			int MZTextY = rect.top + 50;
			MoveWindow(MZText, 0, MZTextY, 100, 20, TRUE);
			SendMessageW(GetDlgItem(hwnd, 2), WM_SETFONT, reinterpret_cast<WPARAM>(segoe20), NULL);

			file.seekg(0, std::ios::end);
			size_t size = file.tellg();
			file.seekg(0);

			char* buffer = new char[size];
			file.read(buffer, size);

			IMAGE_DOS_HEADER* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(buffer);

			if (dos->e_magic != IMAGE_DOS_SIGNATURE)
			{
				HWND MZInvalidText = CreateWindowW(
					L"STATIC",
					L"Invalid",
					WS_CHILD | WS_VISIBLE,
					0, 0, 100, 20,
					hwnd,
					reinterpret_cast<HMENU>(3),
					NULL,
					NULL
				);

				int invalidTextX = rect.left + 26;
				int invalidTextY = MZTextY;
				MoveWindow(MZInvalidText, invalidTextX, invalidTextY, 100, 20, TRUE);
				SendMessageW(GetDlgItem(hwnd, 3), WM_SETFONT, reinterpret_cast<WPARAM>(segoe20), NULL);
			}
			else
			{
				HWND MZValidText = CreateWindowW(
					L"STATIC",
					L"Valid",
					WS_CHILD | WS_VISIBLE,
					0, 0, 100, 20,
					hwnd,
					reinterpret_cast<HMENU>(3),
					NULL,
					NULL
				);

				int validTextX = rect.left + 26;
				int validTextY = MZTextY;
				MoveWindow(MZValidText, validTextX, validTextY, 100, 20, TRUE);
				SendMessageW(GetDlgItem(hwnd, 3), WM_SETFONT, reinterpret_cast<WPARAM>(segoe20), NULL);

				IMAGE_NT_HEADERS* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(buffer + dos->e_lfanew);

				if (nt->Signature != IMAGE_NT_SIGNATURE)
					MessageBoxW(NULL, L"Nt headers missing", L"Nt headers missing", 1);
				else 
				{
					HWND imageEntryBaseText = CreateWindowW(
						L"STATIC",
						L"Image entry base:",
						WS_CHILD | WS_VISIBLE,
						0, 0, 120, 20,
						hwnd,
						reinterpret_cast<HMENU>(4),
						NULL,
						NULL
					);

					int imageEntryBaseTextY = validTextY + 20;
					MoveWindow(imageEntryBaseText, 0, imageEntryBaseTextY, 120, 20, TRUE);
					SendMessageW(GetDlgItem(hwnd, 4), WM_SETFONT, reinterpret_cast<WPARAM>(segoe20), NULL);

					std::wstringstream imageBase;
					imageBase << "0x" << std::hex << std::uppercase << nt->OptionalHeader.ImageBase;
					std::wstring imageBaseText = imageBase.str();

					HWND imageEntryBaseValueText = CreateWindowW(
						L"STATIC",
						imageBaseText.c_str(),
						WS_CHILD | WS_VISIBLE,
						0, 0, 100, 20,
						hwnd,
						reinterpret_cast<HMENU>(5),
						NULL,
						NULL
					);

					int imageEntryBaseValueTextX = rect.left + 120;
					int imageEntryBaseValueTextY = imageEntryBaseTextY;
					MoveWindow(imageEntryBaseValueText, imageEntryBaseValueTextX, imageEntryBaseValueTextY, 100, 20, TRUE);
					SendMessageW(GetDlgItem(hwnd, 5), WM_SETFONT, reinterpret_cast<WPARAM>(segoe20), NULL);

					HWND sectionText = CreateWindowW(
						L"STATIC",
						L"Sections: ",
						WS_CHILD | WS_VISIBLE,
						0, 0, 100, 20,
						hwnd,
						reinterpret_cast<HMENU>(6),
						NULL,
						NULL
					);

					int sectionTextY = imageEntryBaseValueTextY + 40;
					MoveWindow(sectionText, 0, sectionTextY, 100, 20, TRUE);
					SendMessageW(GetDlgItem(hwnd, 6), WM_SETFONT, reinterpret_cast<WPARAM>(segoe20), NULL);

					HWND virtualAddrText = CreateWindowW(
						L"STATIC",
						L"Virtual address: ",
						WS_CHILD | WS_VISIBLE,
						0, 0, 200, 20,
						hwnd,
						reinterpret_cast<HMENU>(7),
						NULL,
						NULL
					);

					int virtualAddrTextX = rect.left + 410;
					int virtualAddrTextY = sectionTextY;
					MoveWindow(virtualAddrText, virtualAddrTextX, virtualAddrTextY, 200, 20, TRUE);
					SendMessageW(GetDlgItem(hwnd, 7), WM_SETFONT, reinterpret_cast<WPARAM>(segoe20), NULL);

					HWND pointerToRawText = CreateWindowW(
						L"STATIC",
						L"Pointer to raw data: ",
						WS_CHILD | WS_VISIBLE,
						0, 0, 200, 20,
						hwnd,
						reinterpret_cast<HMENU>(8),
						NULL,
						NULL
					);

					int pointerToRawTextX = virtualAddrTextX + 410;
					int pointerToRawTextY = virtualAddrTextY;
					MoveWindow(pointerToRawText, pointerToRawTextX, pointerToRawTextY, 200, 20, TRUE);
					SendMessageW(GetDlgItem(hwnd, 8), WM_SETFONT, reinterpret_cast<WPARAM>(segoe20), NULL);

					HWND sizeOfRawText = CreateWindowW(
						L"STATIC",
						L"Size of raw data: ",
						WS_CHILD | WS_VISIBLE,
						0, 0, 200, 20,
						hwnd,
						reinterpret_cast<HMENU>(9),
						NULL,
						NULL
					);

					int sizeOfRawTextX = pointerToRawTextX + 410;
					int sizeOfRawTextY = pointerToRawTextY;
					MoveWindow(sizeOfRawText, sizeOfRawTextX, sizeOfRawTextY, 200, 20, TRUE);
					SendMessageW(GetDlgItem(hwnd, 9), WM_SETFONT, reinterpret_cast<WPARAM>(segoe20), NULL);
					
					IMAGE_SECTION_HEADER* sections = IMAGE_FIRST_SECTION(nt);

					std::vector<HWND> sectionNameText;
					std::vector<HWND> virtualAddrVecText;
					std::vector<HWND> pointerToRawVecText;
					std::vector<HWND> sizeOfRawVecText;

					int sectionNameTextY = sectionTextY + 20;

					int virtualAddrVecTextX = virtualAddrTextX;
					int virtualAddrVecTextY = virtualAddrTextY + 20;

					int pointerToRawVecTextX = pointerToRawTextX;
					int pointerToRawVecTextY = pointerToRawTextY + 20;

					int sizeOfRawVecTextX = sizeOfRawTextX;
					int sizeOfRawVecTextY = sizeOfRawTextY + 20;

					for (int i = 0; i < nt->FileHeader.NumberOfSections; i++)
					{
						char name[9] = { 0 };
						memcpy(name, sections[i].Name, 8);
						wchar_t wName[9] = { 0 };
						MultiByteToWideChar(CP_ACP, 0, name, -1, wName, 9);

						wchar_t virtualAddr[32];
						swprintf(virtualAddr, 32, L"0x%08X", sections[i].VirtualAddress);

						wchar_t pointerToRaw[32];
						swprintf(pointerToRaw, 32, L"0x%08X", sections[i].PointerToRawData);

						wchar_t sizeOfRaw[32];
						swprintf(sizeOfRaw, 32, L"0x%08X", sections[i].SizeOfRawData);

						sectionNameText.push_back(CreateWindowW(
							L"STATIC",
							wName,
							WS_CHILD | WS_VISIBLE,
							0, 0, 100, 20,
							hwnd,
							reinterpret_cast<HMENU>(10),
							NULL,
							NULL
						));

						MoveWindow(sectionNameText[i], 0, sectionNameTextY, 100, 20, TRUE);
						SendMessageW(sectionNameText[i], WM_SETFONT, reinterpret_cast<WPARAM>(segoe20), NULL);
						sectionNameTextY += 20;

						virtualAddrVecText.push_back(CreateWindowW(
							L"STATIC",
							virtualAddr,
							WS_CHILD | WS_VISIBLE,
							0, 0, 100, 20,
							hwnd,
							reinterpret_cast<HMENU>(11),
							NULL,
							NULL
						));

						MoveWindow(virtualAddrVecText[i], virtualAddrVecTextX, virtualAddrVecTextY, 100, 20, TRUE);
						SendMessageW(virtualAddrVecText[i], WM_SETFONT, reinterpret_cast<WPARAM>(segoe20), NULL);
						virtualAddrVecTextY += 20;

						pointerToRawVecText.push_back(CreateWindowW(
							L"STATIC",
							pointerToRaw,
							WS_CHILD | WS_VISIBLE,
							0, 0, 100, 20,
							hwnd,
							reinterpret_cast<HMENU>(12),
							NULL,
							NULL
						));

						MoveWindow(pointerToRawVecText[i], pointerToRawVecTextX, pointerToRawVecTextY, 100, 20, TRUE);
						SendMessageW(pointerToRawVecText[i], WM_SETFONT, reinterpret_cast<WPARAM>(segoe20), NULL);
						pointerToRawVecTextY += 20;

						sizeOfRawVecText.push_back(CreateWindowW(
							L"STATIC",
							sizeOfRaw,
							WS_CHILD | WS_VISIBLE,
							0, 0, 100, 20,
							hwnd,
							reinterpret_cast<HMENU>(13),
							NULL,
							NULL
						));

						MoveWindow(sizeOfRawVecText[i], sizeOfRawVecTextX, sizeOfRawVecTextY, 100, 20, TRUE);
						SendMessageW(sizeOfRawVecText[i], WM_SETFONT, reinterpret_cast<WPARAM>(segoe20), NULL);
						sizeOfRawVecTextY += 20;
					}
				}
			}

			ShowWindow(hwnd, TRUE);

			return 0;
		}

		case WM_PAINT:
		{
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hwnd, &ps);

			FillRect(hdc, &ps.rcPaint, bBrush);

			EndPaint(hwnd, &ps);
			return 0;
		}

		case WM_CTLCOLORSTATIC:
		{
			HDC hdc = reinterpret_cast<HDC>(wParam);

			SetBkMode(hdc, TRANSPARENT);
			SetTextColor(hdc, RGB(255, 255, 255));

			return reinterpret_cast<INT_PTR>(GetStockObject(NULL_BRUSH));
		}
	}

	return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

HFONT RxCreateSegoe(int size)
{
	HFONT hFont = CreateFontW(
		size,
		0, 0, 0,
		FW_NORMAL,
		FALSE, FALSE, FALSE,
		DEFAULT_CHARSET,
		OUT_OUTLINE_PRECIS,
		CLIP_DEFAULT_PRECIS,
		CLEARTYPE_QUALITY,
		VARIABLE_PITCH,
		L"Segoe UI"
	);

	return hFont;
}