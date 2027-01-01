#include "BackEndLib/Internet.h"
#include "FrontEndLib/Screen.h"

bool CInternet::Init(const char*, bool) { return true; }
void CInternet::Deinit() {}
bool CInternet::HttpGet(const string&, UINT* handle, CPostData*) {
    if (handle) *handle = 0;
    return false;
}
int CInternet::GetStatus(UINT) { return CURLE_COULDNT_CONNECT; }
long CInternet::GetErrorResponseCode(UINT) { return 0; }
UINT CInternet::GetBytesCompleted(UINT) { return 0; }
CStretchyBuffer* CInternet::GetResults(UINT, bool) { return nullptr; }
bool CInternet::CancelRequest(UINT) { return false; }
bool CScreen::PlayVideoBuffer(CStretchyBuffer&, SDL_Window*, int, int) { return false; }
