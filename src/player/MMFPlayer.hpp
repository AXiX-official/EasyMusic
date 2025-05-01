#pragma once

#pragma comment(lib, "shlwapi")
#pragma comment(lib, "mf")
#pragma comment(lib, "mfplat")
#pragma comment(lib, "mfuuid")
#pragma comment(lib, "strmiids")
#pragma comment(lib, "user32")
#pragma comment(lib, "ole32")

#include <new>
#include <windows.h>
#include <shobjidl.h> 
#include <shlwapi.h>
#include <assert.h>
#include <strsafe.h>

// Media Foundation headers
#include <mfapi.h>
#include <mfidl.h>
#include <mferror.h>
#include <evr.h>

#include <iostream>

namespace {
    template <class T> void SafeRelease(T **ppT) {
        if (*ppT)
        {
            (*ppT)->Release();
            *ppT = NULL;
        }
    }

    template <class Q>
    HRESULT GetEventObject(IMFMediaEvent *pEvent, Q **ppObject) {
        *ppObject = NULL;   // zero output

        PROPVARIANT var;
        HRESULT hr = pEvent->GetValue(&var);
        if (SUCCEEDED(hr)) {
            if (var.vt == VT_UNKNOWN) {
                hr = var.punkVal->QueryInterface(ppObject);
            } else {
                hr = MF_E_INVALIDTYPE;
            }
            PropVariantClear(&var);
        }
        return hr;
    }

    //  Create a media source from a URL.
    HRESULT CreateMediaSource(PCWSTR sURL, IMFMediaSource **ppSource) {
        MF_OBJECT_TYPE ObjectType = MF_OBJECT_INVALID;

        IMFSourceResolver* pSourceResolver = NULL;
        IUnknown* pSource = NULL;

        // Create the source resolver.
        HRESULT hr = MFCreateSourceResolver(&pSourceResolver);
        if (FAILED(hr)) {
            goto done;
        }

        // Use the source resolver to create the media source.

        // Note: For simplicity this sample uses the synchronous method to create 
        // the media source. However, creating a media source can take a noticeable
        // amount of time, especially for a network source. For a more responsive 
        // UI, use the asynchronous BeginCreateObjectFromURL method.

        hr = pSourceResolver->CreateObjectFromURL(
            sURL,                       // URL of the source.
            MF_RESOLUTION_MEDIASOURCE,  // Create a source object.
            NULL,                       // Optional property store.
            &ObjectType,        // Receives the created object type. 
            &pSource            // Receives a pointer to the media source.
            );
        if (FAILED(hr)) {
            goto done;
        }

        // Get the IMFMediaSource interface from the media source.
        hr = pSource->QueryInterface(IID_PPV_ARGS(ppSource));

    done:
        SafeRelease(&pSourceResolver);
        SafeRelease(&pSource);
        return hr;
    }

    //  Create an activation object for a renderer, based on the stream media type.
    HRESULT CreateMediaSinkActivate(
        IMFStreamDescriptor *pSourceSD,     // Pointer to the stream descriptor.
        HWND hVideoWindow,                  // Handle to the video clipping window.
        IMFActivate **ppActivate
    ) {
        IMFMediaTypeHandler *pHandler = NULL;
        IMFActivate *pActivate = NULL;

        // Get the media type handler for the stream.
        HRESULT hr = pSourceSD->GetMediaTypeHandler(&pHandler);
        if (FAILED(hr)) {
            goto done;
        }

        // Get the major media type.
        GUID guidMajorType;
        hr = pHandler->GetMajorType(&guidMajorType);
        if (FAILED(hr)) {
            goto done;
        }
    
        // Create an IMFActivate object for the renderer, based on the media type.
        if (MFMediaType_Audio == guidMajorType) {
            // Create the audio renderer.
            hr = MFCreateAudioRendererActivate(&pActivate);
        } else if (MFMediaType_Video == guidMajorType) {
            // Create the video renderer.
            hr = MFCreateVideoRendererActivate(hVideoWindow, &pActivate);
        } else {
            // Unknown stream type. 
            hr = E_FAIL;
            // Optionally, you could deselect this stream instead of failing.
        }
        if (FAILED(hr)) {
            goto done;
        }
    
        // Return IMFActivate pointer to caller.
        *ppActivate = pActivate;
        (*ppActivate)->AddRef();

    done:
        SafeRelease(&pHandler);
        SafeRelease(&pActivate);
        return hr;
    }

    // Add a source node to a topology.
    HRESULT AddSourceNode(
        IMFTopology *pTopology,           // Topology.
        IMFMediaSource *pSource,          // Media source.
        IMFPresentationDescriptor *pPD,   // Presentation descriptor.
        IMFStreamDescriptor *pSD,         // Stream descriptor.
        IMFTopologyNode **ppNode)         // Receives the node pointer.
    {
        IMFTopologyNode *pNode = NULL;

        // Create the node.
        HRESULT hr = MFCreateTopologyNode(MF_TOPOLOGY_SOURCESTREAM_NODE, &pNode);
        if (FAILED(hr)) {
            goto done;
        }

        // Set the attributes.
        hr = pNode->SetUnknown(MF_TOPONODE_SOURCE, pSource);
        if (FAILED(hr)) {
            goto done;
        }

        hr = pNode->SetUnknown(MF_TOPONODE_PRESENTATION_DESCRIPTOR, pPD);
        if (FAILED(hr)) {
            goto done;
        }

        hr = pNode->SetUnknown(MF_TOPONODE_STREAM_DESCRIPTOR, pSD);
        if (FAILED(hr)) {
            goto done;
        }
        
        // Add the node to the topology.
        hr = pTopology->AddNode(pNode);
        if (FAILED(hr)) {
            goto done;
        }

        // Return the pointer to the caller.
        *ppNode = pNode;
        (*ppNode)->AddRef();

    done:
        SafeRelease(&pNode);
        return hr;
    }

    // Add an output node to a topology.
    HRESULT AddOutputNode(
        IMFTopology *pTopology,     // Topology.
        IMFActivate *pActivate,     // Media sink activation object.
        DWORD dwId,                 // Identifier of the stream sink.
        IMFTopologyNode **ppNode)   // Receives the node pointer.
    {
        IMFTopologyNode *pNode = NULL;

        // Create the node.
        HRESULT hr = MFCreateTopologyNode(MF_TOPOLOGY_OUTPUT_NODE, &pNode);
        if (FAILED(hr)) {
            goto done;
        }

        // Set the object pointer.
        hr = pNode->SetObject(pActivate);
        if (FAILED(hr)) {
            goto done;
        }

        // Set the stream sink ID attribute.
        hr = pNode->SetUINT32(MF_TOPONODE_STREAMID, dwId);
        if (FAILED(hr)) {
            goto done;
        }

        hr = pNode->SetUINT32(MF_TOPONODE_NOSHUTDOWN_ON_REMOVE, FALSE);
        if (FAILED(hr)) {
            goto done;
        }

        // Add the node to the topology.
        hr = pTopology->AddNode(pNode);
        if (FAILED(hr)) {
            goto done;
        }

        // Return the pointer to the caller.
        *ppNode = pNode;
        (*ppNode)->AddRef();

    done:
        SafeRelease(&pNode);
        return hr;
    }
    //</SnippetPlayer.cpp>

    //  Add a topology branch for one stream.
    //
    //  For each stream, this function does the following:
    //
    //    1. Creates a source node associated with the stream. 
    //    2. Creates an output node for the renderer. 
    //    3. Connects the two nodes.
    //
    //  The media session will add any decoders that are needed.

    HRESULT AddBranchToPartialTopology(
        IMFTopology *pTopology,         // Topology.
        IMFMediaSource *pSource,        // Media source.
        IMFPresentationDescriptor *pPD, // Presentation descriptor.
        DWORD iStream,                  // Stream index.
        HWND hVideoWnd)                 // Window for video playback.
    {
        IMFStreamDescriptor *pSD = NULL;
        IMFActivate         *pSinkActivate = NULL;
        IMFTopologyNode     *pSourceNode = NULL;
        IMFTopologyNode     *pOutputNode = NULL;

        BOOL fSelected = FALSE;

        HRESULT hr = pPD->GetStreamDescriptorByIndex(iStream, &fSelected, &pSD);
        if (FAILED(hr)) {
            goto done;
        }

        if (fSelected) {
            // Create the media sink activation object.
            hr = CreateMediaSinkActivate(pSD, hVideoWnd, &pSinkActivate);
            if (FAILED(hr)) {
                goto done;
            }

            // Add a source node for this stream.
            hr = AddSourceNode(pTopology, pSource, pPD, pSD, &pSourceNode);
            if (FAILED(hr)) {
                goto done;
            }

            // Create the output node for the renderer.
            hr = AddOutputNode(pTopology, pSinkActivate, 0, &pOutputNode);
            if (FAILED(hr)) {
                goto done;
            }

            // Connect the source node to the output node.
            hr = pSourceNode->ConnectOutput(0, pOutputNode, 0);
        }
        // else: If not selected, don't add the branch. 

    done:
        SafeRelease(&pSD);
        SafeRelease(&pSinkActivate);
        SafeRelease(&pSourceNode);
        SafeRelease(&pOutputNode);
        return hr;
    }

    //  Create a playback topology from a media source.
    HRESULT CreatePlaybackTopology(
        IMFMediaSource *pSource,          // Media source.
        IMFPresentationDescriptor *pPD,   // Presentation descriptor.
        HWND hVideoWnd,                   // Video window.
        IMFTopology **ppTopology,         // Receives a pointer to the topology.
        bool enableVideo)
    {
        IMFTopology *pTopology = NULL;
        DWORD cSourceStreams = 0;

        // Create a new topology.
        HRESULT hr = MFCreateTopology(&pTopology);
        if (FAILED(hr)) {
            goto done;
        }

        // Get the number of streams in the media source.
        hr = pPD->GetStreamDescriptorCount(&cSourceStreams);
        if (FAILED(hr)) {
            goto done;
        }

        // For each stream, create the topology nodes and add them to the topology.
        for (DWORD i = 0; i < cSourceStreams; i++) {
            if (enableVideo) {
                hr = AddBranchToPartialTopology(pTopology, pSource, pPD, i, hVideoWnd);
                if (FAILED(hr)) {
                    goto done;
                }
            } else {
                IMFStreamDescriptor *pSD = NULL;
                BOOL fSelected = FALSE;
        
                hr = pPD->GetStreamDescriptorByIndex(i, &fSelected, &pSD);
                if (FAILED(hr)) {
                    goto done;
                }
        
                if (fSelected) {
                    IMFMediaTypeHandler *pHandler = NULL;
                    GUID guidMajorType;
        
                    hr = pSD->GetMediaTypeHandler(&pHandler);
                    if (FAILED(hr)) {
                        SafeRelease(&pSD);
                        goto done;
                    }
        
                    hr = pHandler->GetMajorType(&guidMajorType);
                    SafeRelease(&pHandler);
                    if (FAILED(hr)) {
                        SafeRelease(&pSD);
                        goto done;
                    }
        
                    // Only add audio streams to the topology
                    if (guidMajorType == MFMediaType_Audio) {
                        hr = AddBranchToPartialTopology(pTopology, pSource, pPD, i, hVideoWnd);
                        if (FAILED(hr)) {
                            SafeRelease(&pSD);
                            goto done;
                        }
                    }
        
                    SafeRelease(&pSD);
                }
            }
        }

        // Return the IMFTopology pointer to the caller.
        *ppTopology = pTopology;
        (*ppTopology)->AddRef();

    done:
        SafeRelease(&pTopology);
        return hr;
    }

    HRESULT GetSourceDuration(IMFMediaSource *pSource, MFTIME *pDuration) {
        *pDuration = 0;

        IMFPresentationDescriptor *pPD = NULL;

        HRESULT hr = pSource->CreatePresentationDescriptor(&pPD);
        if (SUCCEEDED(hr)) {
            hr = pPD->GetUINT64(MF_PD_DURATION, (UINT64*)pDuration);
            pPD->Release();
        }
        return hr;
    }
}


inline const UINT WM_APP_PLAYER_EVENT = WM_APP + 1;   

enum class MMFPlayerState {
    Closed = 0,     // No session.
    Ready,          // Session was created, ready to open a file. 
    OpenPending,    // Session is opening a file.
    Started,        // Session is playing a file.
    Paused,         // Session is paused.
    Stopped,        // Session is stopped (ready to play). 
    Closing         // Application has closed the session, but is waiting for MESessionClosed.
};

class MMFPlayer : public IMFAsyncCallback {
    public:
        //  Static class method to create the MMFPlayer object.
        static HRESULT CreateInstance(
            bool enableVideo,
            MMFPlayer **ppPlayer)           // Receives a pointer to the MMFPlayer object.
        {
            if (ppPlayer == NULL) {
                return E_POINTER;
            }

            MMFPlayer *pPlayer = new (std::nothrow) MMFPlayer(enableVideo);
            if (pPlayer == NULL) {
                return E_OUTOFMEMORY;
            }

            HRESULT hr = pPlayer->Initialize();
            if (SUCCEEDED(hr)) {
                *ppPlayer = pPlayer;
            } else {
                pPlayer->Release();
            }
            return hr;
        }

        // IUnknown methods
        STDMETHODIMP QueryInterface(REFIID riid, void** ppv) {
            static const QITAB qit[] = {
                QITABENT(MMFPlayer, IMFAsyncCallback),
                { 0 }
            };
            return QISearch(this, qit, riid, ppv);
        }

        STDMETHODIMP_(ULONG) AddRef() {
            return InterlockedIncrement(&m_nRefCount);
        }

        STDMETHODIMP_(ULONG) Release() {
            ULONG uCount = InterlockedDecrement(&m_nRefCount);
            if (uCount == 0) {
                delete this;
            }
            return uCount;
        }

        // IMFAsyncCallback methods
        STDMETHODIMP  GetParameters(DWORD*, DWORD*) {
            // Implementation of this method is optional.
            return E_NOTIMPL;
        }

        //  Callback for the asynchronous BeginGetEvent method.
        STDMETHODIMP  Invoke(IMFAsyncResult* pResult) {
            MediaEventType meType = MEUnknown;  // Event type

            IMFMediaEvent *pEvent = NULL;

            // Get the event from the event queue.
            HRESULT hr = m_pSession->EndGetEvent(pResult, &pEvent);
            if (FAILED(hr)) {
                goto done;
            }

            // Get the event type. 
            hr = pEvent->GetType(&meType);
            if (FAILED(hr)) {
                goto done;
            }

            if (meType == MESessionClosed) {
                // The session was closed. 
                // The application is waiting on the m_hCloseEvent event handle. 
                SetEvent(m_hCloseEvent);
            } else {
                // For all other events, get the next event in the queue.
                hr = m_pSession->BeginGetEvent(this, NULL);
                if (FAILED(hr)) {
                    goto done;
                }
            }

            // Check the application state. 
                
            // If a call to IMFMediaSession::Close is pending, it means the 
            // application is waiting on the m_hCloseEvent event and
            // the application's message loop is blocked. 

            // Otherwise, post a private window message to the application. 

            if (m_state != MMFPlayerState::Closing) {
                // Leave a reference count on the event.
                pEvent->AddRef();

                PostMessage(m_hwndEvent, WM_APP_PLAYER_EVENT, 
                    (WPARAM)pEvent, (LPARAM)meType);
            }

        done:
            SafeRelease(&pEvent);
            return S_OK;
        }

        // Playback
        //  Open a URL for playback.
        HRESULT       OpenURL(const WCHAR *sURL, bool enableLoop) {
            // 1. Create a new media session.
            // 2. Create the media source.
            // 3. Create the topology.
            // 4. Queue the topology [asynchronous]
            // 5. Start playback [asynchronous - does not happen in this method.]
            if (m_pSource) {
                m_pSource->Shutdown();
                SafeRelease(&m_pSource);
            }
            
            IMFTopology *pTopology = NULL;
            IMFPresentationDescriptor* pSourcePD = NULL;

            m_bLoop = enableLoop;

            // Create the media session.
            HRESULT hr = CreateSession();
            if (FAILED(hr)) {
                goto done;
            }

            // Create the media source.
            hr = CreateMediaSource(sURL, &m_pSource);
            if (FAILED(hr)) {
                goto done;
            }

            // Create the presentation descriptor for the media source.
            hr = m_pSource->CreatePresentationDescriptor(&pSourcePD);
            if (FAILED(hr)) {
                goto done;
            }

            // Create a partial topology.
            hr = CreatePlaybackTopology(m_pSource, pSourcePD, m_hwndVideo, &pTopology, m_bEnableVideo);
            if (FAILED(hr)) {
                goto done;
            }

            // Set the topology on the media session.
            hr = m_pSession->SetTopology(0, pTopology);
            if (FAILED(hr)) {
                goto done;
            }

            m_state = MMFPlayerState::OpenPending;

            // If SetTopology succeeds, the media session will queue an 
            // MESessionTopologySet event.

        done:
            if (FAILED(hr)) {
                m_state = MMFPlayerState::Closed;
            }

            SafeRelease(&pSourcePD);
            SafeRelease(&pTopology);
            return hr;
        }

        //  Start playback from paused or stopped.
        HRESULT       Play() {
            if (m_state != MMFPlayerState::Paused && m_state != MMFPlayerState::Stopped) {
                return MF_E_INVALIDREQUEST;
            }
            if (m_pSession == NULL || m_pSource == NULL) {
                return E_UNEXPECTED;
            }
            return StartPlayback();
        }
        //  Pause playback.
        HRESULT       Pause() {
            if (m_state != MMFPlayerState::Started) {
                return MF_E_INVALIDREQUEST;
            }
            if (m_pSession == NULL || m_pSource == NULL) {
                return E_UNEXPECTED;
            }

            HRESULT hr = m_pSession->Pause();
            if (SUCCEEDED(hr)) {
                m_state = MMFPlayerState::Paused;
            }

            return hr;
        }
        // Stop playback.
        HRESULT       Stop() {
            if (m_state != MMFPlayerState::Started && m_state != MMFPlayerState::Paused) {
                return MF_E_INVALIDREQUEST;
            }
            if (m_pSession == NULL) {
                return E_UNEXPECTED;
            }

            HRESULT hr = m_pSession->Stop();
            if (SUCCEEDED(hr)) {
                m_state = MMFPlayerState::Stopped;
            }
            return hr;
        }
        //  Release all resources held by this object.
        HRESULT       Shutdown() {
            // Close the session
            HRESULT hr = CloseSession();

            // Shutdown the Media Foundation platform
            MFShutdown();

            if (m_hCloseEvent) {
                CloseHandle(m_hCloseEvent);
                m_hCloseEvent = NULL;
            }

            return hr;
        }
        HRESULT       HandleEvent(UINT_PTR pEventPtr) {
            HRESULT hrStatus = S_OK;            
            MediaEventType meType = MEUnknown;  

            IMFMediaEvent *pEvent = (IMFMediaEvent*)pEventPtr;

            if (pEvent == NULL) {
                return E_POINTER;
            }

            // Get the event type.
            HRESULT hr = pEvent->GetType(&meType);
            if (FAILED(hr)) {
                goto done;
            }

            // Get the event status. If the operation that triggered the event 
            // did not succeed, the status is a failure code.
            hr = pEvent->GetStatus(&hrStatus);

            // Check if the async operation succeeded.
            if (SUCCEEDED(hr) && FAILED(hrStatus))  {
                hr = hrStatus;
            }
            if (FAILED(hr)) {
                goto done;
            }

            switch(meType) {
            case MESessionTopologyStatus:
                hr = OnTopologyStatus(pEvent);
                break;

            case MEEndOfPresentation:
                hr = OnPresentationEnded(pEvent);
                break;

            case MENewPresentation:
                hr = OnNewPresentation(pEvent);
                break;

            default:
                hr = OnSessionEvent(pEvent, meType);
                break;
            }

        done:
            SafeRelease(&pEvent);
            return hr;
        }
        MMFPlayerState   GetState() const { return m_state; }

        // Video functionality
        //  Repaint the video window. Call this method on WM_PAINT.
        HRESULT       Repaint() {
            if (m_pVideoDisplay) {
                return m_pVideoDisplay->RepaintVideo();
            } else {
                return S_OK;
            }
        }
        //  Resize the video rectangle.
        //
        //  Call this method if the size of the video window changes.
        HRESULT       ResizeVideo(WORD width, WORD height) {
            if (m_pVideoDisplay) {
                // Set the destination rectangle.
                // Leave the default source rectangle (0,0,1,1).

                RECT rcDest = { 0, 0, width, height };

                return m_pVideoDisplay->SetVideoPosition(NULL, &rcDest);
            } else {
                return S_OK;
            }
        }
        
        BOOL          HasVideo() const { return (m_pVideoDisplay != NULL);  }

        uint64_t      GetDuration() {
            MFTIME duration = 0;
            GetSourceDuration(m_pSource, &duration);
            return duration / 10000;
        }

        uint64_t      GetPosition() {
            IMFClock *pClock = NULL;
            IMFPresentationClock *pPresentationClock = NULL;
            MFTIME currentTime = 0;

            // Get the clock from the media session.
            HRESULT hr = m_pSession->GetClock(&pClock);
            if (FAILED(hr)) {
                goto done;
            }

            // Query for the IMFPresentationClock interface.
            hr = pClock->QueryInterface(IID_PPV_ARGS(&pPresentationClock));
            if (FAILED(hr)) {
                goto done;
            }

            // Get the current time from the presentation clock.
            hr = pPresentationClock->GetTime(&currentTime);
            if (FAILED(hr)) {
                goto done;
            }

            // Convert the time from 100-nanosecond units to seconds.
            currentTime /= 10000;

        done:
            SafeRelease(&pClock);
            SafeRelease(&pPresentationClock);
            return currentTime;
        }

        float         GetVolume() {
            if (m_state != MMFPlayerState::Started && m_state != MMFPlayerState::Paused && m_state != MMFPlayerState::Stopped) {
                return m_Volume;
            }
            IMFSimpleAudioVolume* m_pVolume = nullptr;
            float volume = 0.0f;
            HRESULT hr = MFGetService(
                m_pSession, 
                MR_POLICY_VOLUME_SERVICE, 
                IID_PPV_ARGS(&m_pVolume)
            );
            if (SUCCEEDED(hr)) {
                m_pVolume->GetMasterVolume(&volume);
                m_pVolume->Release();
                return volume;
            }
            return 1.0;
        }

        void          SetVolume(float volume) {
            m_Volume = volume;
            if (m_state != MMFPlayerState::Started && m_state != MMFPlayerState::Paused && m_state != MMFPlayerState::Stopped) {
                return;
            }
            IMFSimpleAudioVolume* m_pVolume = nullptr;
            HRESULT hr = MFGetService(
                m_pSession, 
                MR_POLICY_VOLUME_SERVICE, 
                IID_PPV_ARGS(&m_pVolume)
            );
            if (SUCCEEDED(hr)) {
                m_pVolume->SetMasterVolume(volume);
                m_pVolume->Release();
            }
        }

        HRESULT       SetPosition(long position) {
            MFTIME hnsPosition = position * 10000;
            MMFPlayerState prevState = m_state;

            if (m_state == MMFPlayerState::OpenPending) {
                HRESULT hr = m_pSession->Stop();
                if (FAILED(hr)) {
                    return hr;
                }
                m_state = MMFPlayerState::Stopped;
            }

            if (m_pSession == NULL) {
                return MF_E_INVALIDREQUEST;
            }

            HRESULT hr = S_OK;

            PROPVARIANT varStart;
            varStart.vt = VT_I8;
            varStart.hVal.QuadPart = hnsPosition;

            hr =  m_pSession->Start(NULL, &varStart);

            if (SUCCEEDED(hr)) {
                // 恢复播放状态
                if (prevState == MMFPlayerState::Started) {
                    hr = m_pSession->Start(NULL, NULL);
                }
            }
            return hr;
        }

    protected:
        
        // Constructor is private. Use static CreateInstance method to instantiate.
        MMFPlayer(bool enableVideo) : 
            m_pSession(NULL),
            m_pSource(NULL),
            m_pVideoDisplay(NULL),
            m_state(MMFPlayerState::Closed),
            m_hCloseEvent(NULL),
            m_nRefCount(1),
            m_Volume(1.0),
            m_bEnableVideo(enableVideo),
            m_hMsgThread(NULL),
            m_bLoop(false)
        {
        }

        // Destructor is private. Caller should call Release.
        virtual ~MMFPlayer() {
            assert(m_pSession == NULL);  
            // If FALSE, the app did not call Shutdown().

            // When MMFPlayer calls IMediaEventGenerator::BeginGetEvent on the
            // media session, it causes the media session to hold a reference 
            // count on the MMFPlayer. 
            
            // This creates a circular reference count between MMFPlayer and the 
            // media session. Calling Shutdown breaks the circular reference 
            // count.

            // If CreateInstance fails, the application will not call 
            // Shutdown. To handle that case, call Shutdown in the destructor. 

            Shutdown();
            if (m_hMsgThread) {
                PostThreadMessage(GetThreadId(m_hMsgThread), WM_QUIT, 0, 0);
                WaitForSingleObject(m_hMsgThread, 1000);
                CloseHandle(m_hMsgThread);
            }
            if (m_bEnableVideo) {
                DestroyWindow(m_hwndVideo);
            } else {
                DestroyWindow(m_hwndEvent);
            }
        }

        HRESULT Initialize() {
            // Start up Media Foundation platform.
            HRESULT hr = MFStartup(MF_VERSION);
            if (SUCCEEDED(hr)) {
                m_hCloseEvent = CreateEvent(NULL, FALSE, FALSE, NULL);
                if (m_hCloseEvent == NULL) {
                    hr = HRESULT_FROM_WIN32(GetLastError());
                }
            }
            m_hMsgThread = CreateThread(NULL, 0, MessagePump, this, 0, NULL);
            if (m_hMsgThread == NULL) {
                return E_FAIL;
            }
            return hr;
        }

        //  Create a new instance of the media session.
        HRESULT CreateSession() {
            // Close the old session, if any.
            HRESULT hr = CloseSession();
            if (FAILED(hr)) {
                goto done;
            }

            assert(m_state == MMFPlayerState::Closed);

            // Create the media session.
            hr = MFCreateMediaSession(NULL, &m_pSession);
            if (FAILED(hr)) {
                goto done;
            }

            // Start pulling events from the media session
            hr = m_pSession->BeginGetEvent((IMFAsyncCallback*)this, NULL);
            if (FAILED(hr)) {
                goto done;
            }

            m_state = MMFPlayerState::Ready;

        done:
            return hr;
        }
        //  Close the media session. 
        HRESULT CloseSession() {
            //  The IMFMediaSession::Close method is asynchronous, but the 
            //  MMFPlayer::CloseSession method waits on the MESessionClosed event.
            //  
            //  MESessionClosed is guaranteed to be the last event that the 
            //  media session fires.

            HRESULT hr = S_OK;

            SafeRelease(&m_pVideoDisplay);

            // First close the media session.
            if (m_pSession) {
                DWORD dwWaitResult = 0;

                m_state = MMFPlayerState::Closing;
                
                hr = m_pSession->Close();
                // Wait for the close operation to complete
                if (SUCCEEDED(hr)) {
                    dwWaitResult = WaitForSingleObject(m_hCloseEvent, 5000);
                    if (dwWaitResult == WAIT_TIMEOUT) {
                        assert(FALSE);
                    }
                    // Now there will be no more events from this session.
                }
            }

            // Complete shutdown operations.
            if (SUCCEEDED(hr)) {
                // Shut down the media source. (Synchronous operation, no events.)
                if (m_pSource) {
                    (void)m_pSource->Shutdown();
                }
                // Shut down the media session. (Synchronous operation, no events.)
                if (m_pSession) {
                    (void)m_pSession->Shutdown();
                }
            }

            SafeRelease(&m_pSource);
            SafeRelease(&m_pSession);
            m_state = MMFPlayerState::Closed;
            return hr;
        }
        //  Start playback from the current position. 
        HRESULT StartPlayback() {
            assert(m_pSession != NULL);

            PROPVARIANT varStart;
            PropVariantInit(&varStart);

            HRESULT hr = m_pSession->Start(&GUID_NULL, &varStart);
            if (SUCCEEDED(hr)) {
                // Note: Start is an asynchronous operation. However, we
                // can treat our state as being already started. If Start
                // fails later, we'll get an MESessionStarted event with
                // an error code, and we will update our state then.
                m_state = MMFPlayerState::Started;
            }
            PropVariantClear(&varStart);
            return hr;
        }

        // Media event handlers
        virtual HRESULT OnTopologyStatus(IMFMediaEvent *pEvent) {
            UINT32 status; 

            HRESULT hr = pEvent->GetUINT32(MF_EVENT_TOPOLOGY_STATUS, &status);
            if (SUCCEEDED(hr) && (status == MF_TOPOSTATUS_READY)) {
                SafeRelease(&m_pVideoDisplay);

                // Get the IMFVideoDisplayControl interface from EVR. This call is
                // expected to fail if the media file does not have a video stream.

                (void)MFGetService(m_pSession, MR_VIDEO_RENDER_SERVICE, 
                    IID_PPV_ARGS(&m_pVideoDisplay));

                hr = StartPlayback();
                SetVolume(m_Volume);
            }
            return hr;
        }
        //  Handler for MEEndOfPresentation event.
        virtual HRESULT OnPresentationEnded(IMFMediaEvent *pEvent) {
            // The session puts itself into the stopped state automatically.
            m_state = MMFPlayerState::Stopped;

            if (m_bLoop) {
                HRESULT hr = StartPlayback();
                if (FAILED(hr)) {
                    return hr;
                }
            }

            return S_OK;
        }
        //  Handler for MENewPresentation event.
        //
        //  This event is sent if the media source has a new presentation, which 
        //  requires a new topology. 
        virtual HRESULT OnNewPresentation(IMFMediaEvent *pEvent) {
            IMFPresentationDescriptor *pPD = NULL;
            IMFTopology *pTopology = NULL;

            // Get the presentation descriptor from the event.
            HRESULT hr = GetEventObject(pEvent, &pPD);
            if (FAILED(hr)) {
                goto done;
            }

            // Create a partial topology.
            hr = CreatePlaybackTopology(m_pSource, pPD,  m_hwndVideo,&pTopology, m_bEnableVideo);
            if (FAILED(hr)) {
                goto done;
            }

            // Set the topology on the media session.
            hr = m_pSession->SetTopology(0, pTopology);
            if (FAILED(hr)) {
                goto done;
            }

            m_state = MMFPlayerState::OpenPending;

        done:
            SafeRelease(&pTopology);
            SafeRelease(&pPD);
            return S_OK;
        }

        // Override to handle additional session events.
        virtual HRESULT OnSessionEvent(IMFMediaEvent*, MediaEventType) 
        { 
            return S_OK; 
        }
        
        static LRESULT CALLBACK s_WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
            MMFPlayer* pThis = nullptr;
            if (uMsg == WM_NCCREATE) {
                LPCREATESTRUCT lpcs = reinterpret_cast<LPCREATESTRUCT>(lParam);
                pThis = static_cast<MMFPlayer*>(lpcs->lpCreateParams);
                SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pThis));
            } else {
                pThis = reinterpret_cast<MMFPlayer*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
            }
            return pThis ? pThis->InstanceWndProc(hwnd, uMsg, wParam, lParam) : DefWindowProc(hwnd, uMsg, wParam, lParam);
        }

        LRESULT InstanceWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
            switch (uMsg) {
            case WM_APP_PLAYER_EVENT:
                this->HandleEvent(wParam);
                return 0;
            case WM_DESTROY:
                PostQuitMessage(0);
                return 0;
            default:
                return DefWindowProc(hwnd, uMsg, wParam, lParam);
            }
        }

        HRESULT CreateHiddenWindow(HWND *phwnd) {
            WNDCLASSW wc = {0};
            wc.lpfnWndProc = s_WndProc;
            wc.hInstance = GetModuleHandle(NULL);
            wc.lpszClassName = L"MMFPlayerHiddenWindow";
            RegisterClassW(&wc);
    
            *phwnd = CreateWindowExW(
                0, L"MMFPlayerHiddenWindow", L"", 0, 0,0,0,0,
                HWND_MESSAGE, NULL, GetModuleHandle(NULL), this
            );
            return phwnd ? S_OK : E_FAIL;
        }

        static DWORD WINAPI MessagePump(LPVOID lpParam) {
            MMFPlayer* pThis = (MMFPlayer*)lpParam;

            if (pThis->m_bEnableVideo) {
                // To be implemented
            } else {
                pThis->m_hwndVideo = NULL;
                HRESULT hr = pThis->CreateHiddenWindow(&pThis->m_hwndEvent);
                if (FAILED(hr)) {
                    pThis->m_hwndEvent = NULL;
                }
            }

            MSG msg;
            while (GetMessage(&msg, NULL, 0, 0)) {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
            return 0;
        }

    protected:
        long                    m_nRefCount;        // Reference count.

        IMFMediaSession         *m_pSession;
        IMFMediaSource          *m_pSource;
        IMFVideoDisplayControl  *m_pVideoDisplay;

        HWND                    m_hwndVideo;        // Video window.
        HWND                    m_hwndEvent;        // App window to receive events.
        MMFPlayerState          m_state;            // Current state of the media session.
        HANDLE                  m_hCloseEvent;      // Event to wait on while closing.

        float                   m_Volume;
        bool                    m_bEnableVideo;
        HANDLE                  m_hMsgThread;
        bool                    m_bLoop;
};