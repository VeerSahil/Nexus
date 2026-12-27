#pragma once
#include <Windows.h>
#include <Unknwn.h> // For IUnknown

class INexusPlugin : public IUnknown
{
public:
    // INexusPlugin specific method declarations
    virtual HRESULT __stdcall GetPluginName(wchar_t* buffer, DWORD maxChars) = 0;
    virtual HRESULT __stdcall GetPluginVersion(wchar_t* buffer, DWORD maxChars) = 0;
    virtual HRESULT __stdcall GetStatus(wchar_t* buffer, DWORD maxChars) = 0;
};

class IPluginMetrics : public IUnknown
{
public:
    // IPluginMetrics specific method declarations (used in Aggregation)
    virtual HRESULT __stdcall GetMetricSummary(wchar_t* buffer, DWORD maxChars) = 0;
    virtual HRESULT __stdcall GetUptimeSeconds(ULONGLONG* pSeconds) = 0;
};

// TODO: Replace these with fresh GUIDs from PowerShell / Tools -> Create GUID
const CLSID CLSID_NexusPlugin = { 0xc6f7dbc9, 0x348f, 0x43ef, 0x8b, 0x4c, 0xea, 0x6e, 0x25, 0xa9, 0x7d, 0x6a };
// {C6F7DBC9-348F-43EF-8B4C-EA6E25A97D6A}

const IID IID_INexusPlugin = { 0x2290b34e, 0x5668, 0x43d8, 0xb3, 0x3d, 0x65, 0x21, 0xa2, 0xa9, 0x3b, 0xec };
// {2290B34E-5668-43D8-B33D-6521A2A93BEC}

const IID IID_IPluginMetrics = { 0x3eb2bbf8, 0x3bbd, 0x4e6d, 0x95, 0xb2, 0x68, 0x3, 0x3e, 0xf5, 0xe, 0x51 };
// {3EB2BBF8-3BBD-4E6D-95B2-68033EF50E51}

// Factory signature exported by plugin DLL (pUnkOuter != NULL for aggregation)
typedef HRESULT(__stdcall* PFN_CREATE_NEXUS_PLUGIN)(IUnknown* pUnkOuter, REFIID riid, void** ppv);