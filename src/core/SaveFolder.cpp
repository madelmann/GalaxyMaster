// library includes
#include <fstream>
#include <ios>
#include <iterator>
#include <system_error>
#include <utility>

// project includes
#include "core/SaveFolder.hpp"

namespace gm
{
    namespace
    {

        std::optional<std::vector<std::uint8_t>> readFile( const std::filesystem::path& path )
        {
            std::ifstream file( path, std::ios::binary );
            if( !file )
                return std::nullopt;
            std::vector<std::uint8_t> bytes;
            for( std::istreambuf_iterator<char> it( file ), end; it != end; ++it )
                bytes.push_back( static_cast<std::uint8_t>( *it ) );
            return file.bad() ? std::nullopt : std::optional( std::move( bytes ) );
        }

        bool writeFile( const std::filesystem::path& path, const std::vector<std::uint8_t>& bytes )
        {
            std::ofstream file( path, std::ios::binary | std::ios::trunc );
            file.write( reinterpret_cast<const char*>( bytes.data() ), static_cast<std::streamsize>( bytes.size() ) );
            file.close();
            return !file.fail();
        }

    } // namespace

    std::optional<SavedMatch> SaveFolder::load( int slot, std::string& error ) const
    {
        const std::optional<std::vector<std::uint8_t>> bytes = readFile( pathOf( slot ) );
        if( !bytes )
        {
            error = "The file could not be read.";
            return std::nullopt;
        }
        return decodeMatch( *bytes, error );
    }

    std::filesystem::path SaveFolder::pathOf( int slot ) const
    {
        const std::string name = slot == kAutosaveSlot    ? "autosave"
                                 : slot == kQuicksaveSlot ? "quicksave"
                                                          : "slot" + std::to_string( slot );
        return mDirectory / ( name + ".gmsave" );
    }

    bool SaveFolder::save( int slot, const SavedMatch& match, std::string& error ) const
    {
        error = "The match could not be saved.";
        if( mDirectory.empty() || slot < 0 || slot >= kSaveSlots )
            return false;
        std::error_code failure;
        std::filesystem::create_directories( mDirectory, failure );
        const std::filesystem::path path      = pathOf( slot );
        std::filesystem::path       temporary = path;
        temporary += ".new";
        if( !writeFile( temporary, encodeMatch( match ) ) )
        {
            std::filesystem::remove( temporary, failure );
            return false;
        }
        std::filesystem::rename( temporary, path, failure );
        if( failure )
            return false;
        error.clear();
        return true;
    }

    SaveFolder::SaveFolder( std::filesystem::path directory )
    : mDirectory( std::move( directory ) )
    {
    }

    std::vector<SaveSlot> SaveFolder::slots() const
    {
        std::vector<SaveSlot> slots;
        for( int index = 0; index < kSaveSlots; ++index )
        {
            SaveSlot& slot = slots.emplace_back();
            slot.mIndex    = index;
            std::error_code failure;
            if( mDirectory.empty() || !std::filesystem::exists( pathOf( index ), failure ) )
                continue;
            if( const std::optional<std::vector<std::uint8_t>> bytes = readFile( pathOf( index ) ) )
                slot.mSummary = decodeSummary( *bytes, slot.mError );
            else
                slot.mError = "The file could not be read.";
        }
        return slots;
    }

} // namespace gm
