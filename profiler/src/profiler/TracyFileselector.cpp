#include "TracyFileselector.hpp"

#ifndef TRACY_NO_FILESELECTOR
#  ifdef __EMSCRIPTEN__
#    include <emscripten.h>
#  else
#    include "../nfd/nfd.h"
#  endif
#endif

#include <cstdio>

namespace tracy::Fileselector
{

static bool s_hasFailed = false;
static bool s_nfdInitialized = false;
static bool s_nfdError = false;

void Init()
{
#if !defined TRACY_NO_FILESELECTOR && !defined __EMSCRIPTEN__
    const auto res = NFD_Init();
    if( res == NFD_OKAY )
    {
        s_nfdInitialized = true;
    }
    else
    {
        s_nfdError = true;
        fprintf( stderr, "NFD_Init failed: %s\n", NFD_GetError() );
    }
#endif
}

void Shutdown()
{
#if !defined TRACY_NO_FILESELECTOR && !defined __EMSCRIPTEN__
    if( s_nfdInitialized )
    {
        NFD_Quit();
    }
#endif
}

bool HasFailed()
{
    if( s_hasFailed || s_nfdError )
    {
        s_hasFailed = false;
        s_nfdError = false;
        return true;
    }
    else
    {
        return false;
    }
}

#ifdef __EMSCRIPTEN__
static std::function<void(const char*)> s_openFileCallback;

extern "C" int nativeOpenFile()
{
    s_openFileCallback( "upload.tracy" );
    return 0;
}
#endif

static bool OpenFileImpl( const char* ext, const char* desc, const std::function<void(const char*)>& callback )
{
#ifndef TRACY_NO_FILESELECTOR
#  ifdef __EMSCRIPTEN__
    s_openFileCallback = callback;
    EM_ASM( {
        var input = document.createElement( 'input' );
        input.type = 'file';
        input.accept = UTF8ToString( $0 );
        input.onchange = (e) => {
            var file = e.target.files[0];
            var reader = new FileReader();
            reader.readAsArrayBuffer( file );
            reader.onload = () => {
                var buf = reader.result;
                var view = new Uint8Array( buf );
                FS.createDataFile( '/', 'upload.tracy', view, true, true );
                Module.ccall( 'nativeOpenFile', 'number', [], [] );
                FS.unlink( '/upload.tracy' );
            };
        };
        input.click();
    }, ext );
    return true;
#  else
    if( !s_nfdInitialized ) return false;
    nfdu8filteritem_t filter = { desc, ext };
    nfdu8char_t* fn;
    const auto res = NFD_OpenDialogU8( &fn, &filter, 1, nullptr );
    if( res == NFD_OKAY )
    {
        callback( (const char*)fn );
        NFD_FreePathU8( fn );
        return true;
    }
    else if( res == NFD_ERROR )
    {
        fprintf( stderr, "NFD_OpenDialogU8 failed: %s\n", NFD_GetError() );
        return false;
    }
    else
    {
        return false;
    }
#  endif
#endif
    return false;
}

static bool SaveFileImpl( const char* ext, const char* desc, const std::function<void(const char*)>& callback )
{
#if !defined TRACY_NO_FILESELECTOR && !defined __EMSCRIPTEN__
    if( !s_nfdInitialized ) return false;

    nfdu8filteritem_t filter = { desc, ext };
    nfdu8char_t* fn;
    const auto res = NFD_SaveDialogU8( &fn, &filter, 1, nullptr, nullptr );
    if( res == NFD_OKAY )
    {
        callback( (const char*)fn );
        NFD_FreePathU8( fn );
        return true;
    }
    else if( res == NFD_ERROR )
    {
        fprintf( stderr, "NFD_SaveDialogU8 failed: %s\n", NFD_GetError() );
        return false;
    }
    else
    {
        return false;
    }
#endif
    return false;
}

void OpenFile( const char* ext, const char* desc, const std::function<void(const char*)>& callback )
{
    if( s_nfdError || !OpenFileImpl( ext, desc, callback ) ) s_hasFailed = true;
}

void SaveFile( const char* ext, const char* desc, const std::function<void(const char*)>& callback )
{
    if( s_nfdError || !SaveFileImpl( ext, desc, callback ) ) s_hasFailed = true;
}

}
