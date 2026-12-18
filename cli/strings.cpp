#include <sstream>
#include <string>
#include <algorithm>
#include <functional> 
#include <cctype>
#include <cwchar>
#include <cwctype>
#include <cassert>
#include <limits>
#include <locale>
#include <stdexcept>
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#include "strings.h"
using namespace std;

//
//
//
wstring::iterator findFirstNonWhitespace( const wstring::iterator begin, const wstring::iterator end )
{
    return( find_if( begin, end,
                     [](const wint_t c) {
                         return ! std::iswspace(c);
                     } ) );
}

//
//
//
void toUpper( wstring& s )
{
    transform( s.begin(), s.end(), s.begin(), towupper );
}

//
//
//
bool lineIsEmpty( wstring &line )
{
    return( trim( line ).empty() );
}

//
//
//
int stringCompare( const wstring& s1, const wstring& s2, bool caseSensitive )
{
    if( !caseSensitive )
    {
        wstring text1( s1 );
        wstring text2( s2 );

        toUpper( text1 );
        toUpper(text2);

        return text1.compare( text2 );
    }
    else
    {
        return s1.compare( s2 );
    }
}

//
//
//
wstring trim( wstring text )
{
    text.erase( text.begin(),
                find_if( text.begin(), text.end(),
                         [](const wint_t c) {
                             return ! std::iswspace(c);
                         } ) );
    text.erase( find_if( text.rbegin(), text.rend(),
                         [](const wint_t c) {
                             return ! std::iswspace(c);
                         } ).base(),
                text.end() );
    return text;
}

//
//
//
void split( wstring& text, wchar_t delimiter, wstrings& items )
{
    wstring::size_type start, end, len;

    end = wstring::npos;
    while( true )
    {
        start = end + 1;
        end = text.find( delimiter, start );

        if( end == wstring::npos )
            len = text.size() + 1;
        else
            len = end - start;

        wstring item = wstring( text.substr( start, len ) );
        items.push_back( item );

        if( end == wstring::npos ) break;
    }
}

//
//
//
double stringToNumber( wstring& text )
{
    wstring::size_type endptr;
    double number = std::stod( text, &endptr );
    // the conversion is successful only when no text remains after the number
    if( endptr != text.length() )
    {
        throw new std::invalid_argument( "stringToNumber called on a text that contains characters after the number" );
    }
    return( number );
}

//
//
//
bool stringToNumber( wstring& text, double& number )
{
    try
    {
        number = stringToNumber( text );
        return( true );
    }
    catch( ... )
    {
        assert( true );
        return( false );
    }
}


//
//
//
bool textContainsNumber( IN wstring& text )
{
    double d;
    return( stringToNumber( text, d ) );
}

//
//
//
bool patternMatch( const wchar_t* wstrPattern, const wchar_t* wstrString )
{
    wchar_t chSrc, chPat;

    while( *wstrString )
    {
        chSrc = *wstrString;
        chPat = *wstrPattern;

        if( chPat == L'*' )
        {
            // skip all aterisks that are grouped together
            while( wstrPattern[ 1 ] == L'*' )
            {
                wstrPattern++;
            }

            // sheck if aterisk is at the end. If so, we have a match already.
            chPat = wstrPattern[ 1 ];
            if( !chPat )
            {
                return true;
            }

            // otherwise check if next pattern char matches current char
            if( chPat == chSrc || chPat == L'?' )
            {
                // do recursive check for rest of pattern
                wstrPattern++;
                if( patternMatch( wstrPattern, wstrString ) )
                {
                    return true;
                }

                // no, that didn't work, stick with asterisk
                wstrPattern--;
            }

            // allow any character and continue
            wstrString++;
            continue;
        }

        if( chPat != L'?' )
        {
            // if the next pattern character is not a question mark,
            // src and pat must be identical.
            if( chSrc != chPat )
            {
                return false;
            }
        }

        // advance when pattern character matches string character
        wstrPattern++;
        wstrString++;
    }

    // fail when there is more pattern and pattern does not end in an asterisk
    chPat = *wstrPattern;
    if( chPat && ( chPat != L'*' || wstrPattern[ 1 ] ) )
    {
        return false;
    }

    return true;
}

//
//
//
bool patternMatch( wstring pattern, wstring text )
{
    const wchar_t* wstrPattern = pattern.c_str();
    const wchar_t* wstrText = text.c_str();

    return patternMatch( wstrPattern, wstrText );
}

//
//
//
wstring charToStr( wchar_t c )
{
    wchar_t arr[ 2 ] = { c, 0 };
    return( wstring( arr ) );
}

//
//
//
wstring charArrToStr( const wchar_t* c )
{
    return( wstring( c ) );
}

//
//
//
string wideCharToAnsi( const wstring& text )
{
    string ansiText;
    ansiText.reserve( text.size() );
    for( auto c : text )
    {
        ansiText += static_cast< char > (c);
    }
    return( ansiText );
}

//
//
//
template<typename Char>
static bool decodeBytes( const string& bytes, const codecvt<Char, char, mbstate_t>& decoder,
                         basic_string<Char>& text )
{
    text.resize( bytes.size() );
    if( bytes.empty() ) return true;

    mbstate_t state{};
    const char* next;
    Char* written;
    const char* end = bytes.data() + bytes.size();
    const auto result = decoder.in( state, bytes.data(), end, next,
                                    &text[0], &text[0] + text.size(), written );
    if( result != codecvt_base::ok || next != end ) return false;
    text.resize( static_cast<size_t>( written - &text[0] ) );
    return true;
}

bool localeToWideChar( const string& bytes, const locale& loc, wstring& text )
{
    return decodeBytes( bytes, use_facet<codecvt<wchar_t, char, mbstate_t>>( loc ), text );
}

#if !defined(_WIN32)
static const codecvt<char32_t, char, mbstate_t>& utf8Codecvt()
{
    return use_facet<codecvt<char32_t, char, mbstate_t>>( locale::classic() );
}
#endif

bool utf8ToWideChar( const string& bytes, wstring& text )
{
#if defined(_WIN32)
    if( bytes.empty() )
    {
        text.clear();
        return true;
    }

    if( bytes.size() > static_cast<size_t>( numeric_limits<int>::max() ) ) return false;
    const int size = static_cast<int>( bytes.size() );
    text.resize( bytes.size() );
    const int written = MultiByteToWideChar( CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(), size, &text[0], size );
    if( written == 0 ) return false;
    text.resize( static_cast<size_t>( written ) );
#else
    u32string codePoints;
    if( !decodeBytes( bytes, utf8Codecvt(), codePoints ) ) return false;
    if( any_of( codePoints.begin(), codePoints.end(), []( char32_t c ) { return c >= 0xD800 && c <= 0xDFFF; } ) )
        return false;
    text.assign( codePoints.begin(), codePoints.end() );
#endif
    return true;
}

string wideCharToUtf8( const wstring& text )
{
    if( text.empty() ) return {};

#if defined(_WIN32)
    if( text.size() > static_cast<size_t>( numeric_limits<int>::max() ) )
        throw range_error( "Output is too large to encode as UTF-8" );
    const int length = static_cast<int>( text.size() );
    const int size = WideCharToMultiByte( CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), length, nullptr, 0, nullptr, nullptr );
    if( size == 0 ) throw range_error( "Invalid UTF-16 output" );
    string bytes( static_cast<size_t>( size ), '\0' );
    if( WideCharToMultiByte( CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), length, &bytes[0], size, nullptr, nullptr ) != size )
        throw range_error( "Invalid UTF-16 output" );
#else
    const u32string codePoints( text.begin(), text.end() );
    const auto& encoder = utf8Codecvt();
    string bytes;
    const auto maxLength = static_cast<size_t>( encoder.max_length() );
    if( text.size() > bytes.max_size() / maxLength )
        throw range_error( "Output is too large to encode as UTF-8" );
    bytes.resize( text.size() * maxLength );
    mbstate_t state{};
    const char32_t* next;
    char* written;
    const char32_t* end = codePoints.data() + codePoints.size();
    const auto result = encoder.out( state, codePoints.data(), end, next,
                                     &bytes[0], &bytes[0] + bytes.size(), written );
    if( result != codecvt_base::ok || next != end ) throw range_error( "Invalid Unicode output" );
    bytes.resize( static_cast<size_t>( written - &bytes[0] ) );
#endif
    return bytes;
}

//
// Predicates for unique() and sort()
//
bool stringCaseSensitiveLess( wstring s1, wstring s2 )
{
    return( stringCompare( s1, s2, true ) < 0 );
}

bool stringCaseInsensitiveLess( wstring s1, wstring s2 )
{
    return( stringCompare( s1, s2, false ) < 0 );
}

bool stringCaseSensitiveEquals( wstring s1, wstring s2 )
{
    return( stringCompare( s1, s2, true ) == 0 );
}

bool stringCaseInsensitiveEquals( wstring s1, wstring s2 )
{
    return( stringCompare( s1, s2, false ) == 0 );
}
