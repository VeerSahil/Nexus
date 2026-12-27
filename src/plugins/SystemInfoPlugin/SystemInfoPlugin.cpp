#include <Windows.h>
#include <stdio.h>
#include "../../common/NexusPlugin.h"

// Non-delegating IUnknown interface for the Inner Object
class INoAggregationIUnknown
{
public:
    virtual HRESULT __stdcall QueryInterface_NoAggregation(REFIID riid, void** ppv) = 0;
    virtual ULONG   __stdcall AddRef_NoAggregation(void) = 0;
    virtual ULONG   __stdcall Release_NoAggregation(void) = 0;
};

// ============================================================
// INNER OBJECT: CPluginMetrics (implements IPluginMetrics)
// ============================================================
class CPluginMetrics : public INoAggregationIUnknown, public IPluginMetrics
{
private:
    LONG m_cRef;
    IUnknown* m_pIUnknownOuter;

public:
    CPluginMetrics(IUnknown* pUnkOuter)
        : m_cRef(1), m_pIUnknownOuter(pUnkOuter) {
    }

    virtual ~CPluginMetrics() {}

    // --- Delegating IUnknown (forwards to Outer if aggregated) ---
    HRESULT __stdcall QueryInterface(REFIID riid, void** ppv) override
    {
        if (m_pIUnknownOuter)
            return m_pIUnknownOuter->QueryInterface(riid, ppv);
        return QueryInterface_NoAggregation(riid, ppv);
    }

    ULONG __stdcall AddRef(void) override
    {
        if (m_pIUnknownOuter)
            return m_pIUnknownOuter->AddRef();
        return AddRef_NoAggregation();
    }

    ULONG __stdcall Release(void) override
    {
        if (m_pIUnknownOuter)
            return m_pIUnknownOuter->Release();
        return Release_NoAggregation();
    }

    // --- Non-delegating IUnknown (actual object control) ---
    HRESULT __stdcall QueryInterface_NoAggregation(REFIID riid, void** ppv) override
    {
        if (!ppv) return E_POINTER;
        *ppv = NULL;

        if (riid == IID_IUnknown)
            *ppv = static_cast<INoAggregationIUnknown*>(this);
        else if (riid == IID_IPluginMetrics)
            *ppv = static_cast<IPluginMetrics*>(this);
        else
            return E_NOINTERFACE;

        reinterpret_cast<IUnknown*>(*ppv)->AddRef();
        return S_OK;
    }

    ULONG __stdcall AddRef_NoAggregation(void) override
    {
        return InterlockedIncrement(&m_cRef);
    }

    ULONG __stdcall Release_NoAggregation(void) override
    {
        ULONG cRef = InterlockedDecrement(&m_cRef);
        if (cRef == 0)
            delete this;
        return cRef;
    }

    // --- IPluginMetrics methods ---
    HRESULT __stdcall GetUptimeSeconds(ULONGLONG* pSeconds) override
    {
        if (!pSeconds) return E_POINTER;
        *pSeconds = GetTickCount64() / 1000;
        return S_OK;
    }

    HRESULT __stdcall GetMetricSummary(wchar_t* buffer, DWORD maxChars) override
    {
        if (!buffer || maxChars == 0) return E_POINTER;

        ULONGLONG totalSec = GetTickCount64() / 1000;
        ULONGLONG hrs = totalSec / 3600;
        ULONGLONG mins = (totalSec % 3600) / 60;
        ULONGLONG secs = totalSec % 60;

        swprintf_s(buffer, maxChars, L"System Uptime: %lluh %llum %llus", hrs, mins, secs);
        return S_OK;
    }
};

// ============================================================
// OUTER OBJECT: CNexusPlugin (aggregates CPluginMetrics)
// ============================================================
class CNexusPlugin : public INexusPlugin
{
private:
    LONG m_cRef;
    IUnknown* m_pIUnknownInner;

public:
    CNexusPlugin() : m_cRef(1), m_pIUnknownInner(NULL) {}

    virtual ~CNexusPlugin()
    {
        if (m_pIUnknownInner)
        {
            m_pIUnknownInner->Release();
            m_pIUnknownInner = NULL;
        }
    }

    HRESULT InitializeInner()
    {
        // Pass Outer's IUnknown (this) to Inner for aggregation
        CPluginMetrics* pInner = new CPluginMetrics(static_cast<IUnknown*>(this));
        if (!pInner) return E_OUTOFMEMORY;

        HRESULT hr = pInner->QueryInterface_NoAggregation(IID_IUnknown, (void**)&m_pIUnknownInner);
        pInner->Release_NoAggregation();
        return hr;
    }

    // --- Outer IUnknown ---
    HRESULT __stdcall QueryInterface(REFIID riid, void** ppv) override
    {
        if (!ppv) return E_POINTER;
        *ppv = NULL;

        if (riid == IID_IUnknown)
            *ppv = static_cast<INexusPlugin*>(this);
        else if (riid == IID_INexusPlugin)
            *ppv = static_cast<INexusPlugin*>(this);
        else if (riid == IID_IPluginMetrics && m_pIUnknownInner)
            return m_pIUnknownInner->QueryInterface(riid, ppv); // Aggregation!
        else
            return E_NOINTERFACE;

        reinterpret_cast<IUnknown*>(*ppv)->AddRef();
        return S_OK;
    }

    ULONG __stdcall AddRef(void) override
    {
        return InterlockedIncrement(&m_cRef);
    }

    ULONG __stdcall Release(void) override
    {
        ULONG cRef = InterlockedDecrement(&m_cRef);
        if (cRef == 0)
            delete this;
        return cRef;
    }

    // --- INexusPlugin methods ---
    HRESULT __stdcall GetPluginName(wchar_t* buffer, DWORD maxChars) override
    {
        if (!buffer || maxChars == 0) return E_POINTER;
        wcscpy_s(buffer, maxChars, L"SystemInfo COM Plugin");
        return S_OK;
    }

    HRESULT __stdcall GetPluginVersion(wchar_t* buffer, DWORD maxChars) override
    {
        if (!buffer || maxChars == 0) return E_POINTER;
        wcscpy_s(buffer, maxChars, L"1.0.0 (Aggregated)");
        return S_OK;
    }

    HRESULT __stdcall GetStatus(wchar_t* buffer, DWORD maxChars) override
    {
        if (!buffer || maxChars == 0) return E_POINTER;
        wcscpy_s(buffer, maxChars, L"Active");
        return S_OK;
    }
};

// ============================================================
// Exported Factory Function
// ============================================================
extern "C" HRESULT __stdcall CreateNexusPlugin(IUnknown* pUnkOuter, REFIID riid, void** ppv)
{
    if (!ppv) return E_POINTER;
    *ppv = NULL;

    // Outer object cannot itself be aggregated in this simple demo
    if (pUnkOuter != NULL)
        return CLASS_E_NOAGGREGATION;

    CNexusPlugin* pOuter = new CNexusPlugin();
    if (!pOuter) return E_OUTOFMEMORY;

    HRESULT hr = pOuter->InitializeInner();
    if (FAILED(hr))
    {
        pOuter->Release();
        return hr;
    }

    hr = pOuter->QueryInterface(riid, ppv);
    pOuter->Release();
    return hr;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved)
{
    return TRUE;
}