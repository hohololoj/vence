#pragma once

#include "win_prelude.h"
#include <winsock2.h>
#include <windows.h>
#include <objbase.h>
#include <rpc.h>
#include <rpcndr.h>
#include <shellapi.h>
#include <ole2.h> 

#include <WebView2.h>
#include <wchar.h>
#include <unordered_map>
#include <iostream>
#include <string>

#define MethodCBArguments WORD flags, DISPPARAMS* params, VARIANT* result
#define MAX_REASONABLE_ARGUMENTS_COUNT 128

#define JS_Number VT_R8
#define JS_String VT_BSTR
#define JS_Bool VT_BOOL
#define JS_Null VT_NULL
#define JS_Undefined VT_EMPTY
#define JS_Object VT_DISPATCH
#define JS_Array VT_DISPATCH

using JSNumber = double;
using JSString = BSTR;

typedef HRESULT (*MethodCB)(WORD flags, DISPPARAMS* params, VARIANT* result);

class VenceAPI;

class FerretDropTarget : public IDropTarget{
	ULONG refCount = 1;
	HWND hwnd;
	VenceAPI* api;

	public: 
		FerretDropTarget(HWND hwnd, VenceAPI* api);

		HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv);

		ULONG STDMETHODCALLTYPE AddRef();
    	ULONG STDMETHODCALLTYPE Release();

		HRESULT STDMETHODCALLTYPE DragEnter(IDataObject *d, DWORD, POINTL pt, DWORD *eff);

		HRESULT STDMETHODCALLTYPE DragOver(DWORD, POINTL pt, DWORD *eff);

		HRESULT STDMETHODCALLTYPE DragLeave();

		HRESULT STDMETHODCALLTYPE Drop(IDataObject *d, DWORD, POINTL, DWORD *eff);
};

class FerretHost : public IDispatch {
private:
    HWND hwnd;
    ULONG refCount;
	int methodsCount;
	std::unordered_map<std::wstring, int> methodIds;
	std::unordered_map<int, MethodCB> methods;

public:
    FerretHost(HWND);

	void Bind(const wchar_t* MethodName, MethodCB);
	
    // ----- IUnknown -----
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
        if (riid == IID_IUnknown || riid == IID_IDispatch) {
            *ppv = this;
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }

    ULONG STDMETHODCALLTYPE AddRef() override {
        return ++refCount;
    }

    ULONG STDMETHODCALLTYPE Release() override {
        ULONG count = --refCount;
        if (count == 0) delete this;
        return count;
    }

    // ----- IDispatch -----
    HRESULT STDMETHODCALLTYPE GetTypeInfoCount(UINT* pctinfo) override {
        *pctinfo = 0;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE GetTypeInfo(UINT, LCID, ITypeInfo**) override {
        return E_NOTIMPL;
    }

    HRESULT STDMETHODCALLTYPE GetIDsOfNames(REFIID, LPOLESTR*, UINT, LCID, DISPID*) override;

    HRESULT STDMETHODCALLTYPE Invoke(DISPID dispId, REFIID, LCID, WORD flags, DISPPARAMS* params, VARIANT* result, EXCEPINFO*, UINT*) override;
};

class FerretVariantHandler{
    
	private:

    VARIANT* variantArgumentsPtr;
    int countExpected;
    UINT totalArgs;
    VARTYPE expectedTypes[MAX_REASONABLE_ARGUMENTS_COUNT];

    void resetCountExpected(int val){
        this->countExpected = val;
    }

    void pushExpectedType(VARTYPE type){
        expectedTypes[countExpected] = type;
        countExpected++;
    }

    VARTYPE popExpectedType(){
        countExpected--;
        return expectedTypes[countExpected];
    }

	public:

    FerretVariantHandler* Arguments(DISPPARAMS* dispatchParams){
        this->variantArgumentsPtr = dispatchParams->rgvarg;
        this->totalArgs = dispatchParams->cArgs;
        return this;
    }

    FerretVariantHandler* Expect(VARTYPE type){
        pushExpectedType(type);
        return this;
    }

    // -1 - OK
    // -2 - cArgs не совпадает с количеством перечисленных типов
    // >0 - Позиция несовпавшего аргумента
    int Check(){
        int countExpectedCopy = this->countExpected;
        if(this->totalArgs != this->countExpected){return -2;}

        for(int i = 0; i < this->totalArgs; i++){
            if(popExpectedType() != variantArgumentsPtr[i].vt){
                this->resetCountExpected(countExpectedCopy);
                return i;
            }
        }

        this->resetCountExpected(countExpectedCopy);
        return -1;
    }

    bool MatchType(VARTYPE expected) const noexcept {
        return variantArgumentsPtr->vt == expected;
    }

    bool CheckFill(DISPPARAMS* dispatchParams){
        if(dispatchParams != nullptr){
            return dispatchParams->cArgs != 0;
        }
        return false;
    }

    //---------Получение---------
    
    JSNumber ParseNumber(int index){
        return this->variantArgumentsPtr[this->totalArgs-1-index].dblVal;
    }

    JSString ParseString(int index){
        return this->variantArgumentsPtr[this->totalArgs-1-index].bstrVal;
    }

    bool ParseBool(int index){
        return this->variantArgumentsPtr[this->totalArgs-1-index].boolVal != VARIANT_FALSE;
    }

	FerretVariantHandler(){
        this->countExpected = 0;
        this->totalArgs = 0;
    }
	~FerretVariantHandler(){}
};

struct WVWindowParams{
	wchar_t title[127];
	int x, y, width, height;
	const wchar_t* className;
	LRESULT (CALLBACK* ServeFunction)(HWND, UINT, WPARAM, LPARAM);
	HINSTANCE hInstance;
};

class Ferret{

	private:

	HWND window;
    HWND dragOverlay = NULL;
	ATOM registeredWindowClass;
	HINSTANCE hInstance;
	FerretHost* host;
    FerretVariantHandler* fVariant;
    FerretDropTarget* ferretDrop;

	ICoreWebView2Environment* env;
    ICoreWebView2Controller* controller;
    
	ATOM RegisterClassName(WVWindowParams&);
    
	HWND CreateBaseEmptyWindow(WVWindowParams&);
    
	public:
    ICoreWebView2_3* webview;
    
	void Crash(const WCHAR* title, const WCHAR* message);

	BOOL CreateWVWindow(WVWindowParams&,  VenceAPI* api);

	void OpenURL(std::wstring url);

    void UpdateOverlayRect();
    void CreateOverlay(VenceAPI* api);
    void ShowOverlay();
    void HideOverlay();
    HWND GetOverlay();

	FerretHost* CreateFerretHost();

    FerretVariantHandler* GetFVariantHandler();

    HWND GetHWND();

	Ferret();
	~Ferret();
};