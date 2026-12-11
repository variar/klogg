/*
 * This file is part of klogg.
 *
 * klogg is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * klogg is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with klogg.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <QSettings>
#include <algorithm>

#include "frozencolumns.h"
#include "log.h"

FrozenColumns::FileState FrozenColumns::fileState( const QString& path ) const
{
    const auto entry = std::find_if( files_.cbegin(), files_.cend(),
                                     [ &path ]( const Entry& e ) { return e.path == path; } );

    return entry != files_.cend() ? entry->state : FileState{};
}

void FrozenColumns::setFileState( const QString& path, const FileState& state )
{
    // Drop this file's entry. The file system is not checked here: this runs on
    // the UI thread and paths on network shares can be slow or unreachable,
    // the oldest entries are dropped instead once there are too many.
    files_.erase( std::remove_if( files_.begin(), files_.end(),
                                  [ &path ]( const Entry& e ) { return e.path == path; } ),
                  files_.end() );

    // Nothing to remember for a file without frozen columns
    if ( !state.main.enabled && !state.filtered.enabled ) {
        return;
    }

    files_.insert( files_.begin(), Entry{ path, state } );

    if ( files_.size() > static_cast<size_t>( MAX_FILES ) ) {
        files_.resize( static_cast<size_t>( MAX_FILES ) );
    }
}

//
// Persistable virtual functions implementation
//

void FrozenColumns::saveToStorage( QSettings& settings ) const
{
    LOG_DEBUG << "FrozenColumns::saveToStorage";

    settings.beginGroup( "FrozenColumns" );
    settings.setValue( "version", FROZENCOLUMNS_VERSION );
    settings.remove( "files" );
    settings.beginWriteArray( "files" );
    for ( auto i = 0u; i < files_.size(); ++i ) {
        const auto& entry = files_[ i ];
        settings.setArrayIndex( static_cast<int>( i ) );
        settings.setValue( "path", entry.path );
        settings.setValue( "mainEnabled", entry.state.main.enabled );
        settings.setValue( "mainColumn", entry.state.main.column );
        settings.setValue( "filteredEnabled", entry.state.filtered.enabled );
        settings.setValue( "filteredColumn", entry.state.filtered.column );
    }
    settings.endArray();
    settings.endGroup();
}

void FrozenColumns::retrieveFromStorage( QSettings& settings )
{
    LOG_DEBUG << "FrozenColumns::retrieveFromStorage";

    files_.clear();

    if ( settings.contains( "FrozenColumns/version" ) ) {
        settings.beginGroup( "FrozenColumns" );
        if ( settings.value( "version" ).toInt() == FROZENCOLUMNS_VERSION ) {
            const auto size = std::min( settings.beginReadArray( "files" ), MAX_FILES );
            for ( int i = 0; i < size; ++i ) {
                settings.setArrayIndex( i );
                Entry entry;
                entry.path = settings.value( "path" ).toString();
                entry.state.main.enabled = settings.value( "mainEnabled" ).toBool();
                entry.state.main.column = std::max( settings.value( "mainColumn" ).toInt(), 0 );
                entry.state.filtered.enabled = settings.value( "filteredEnabled" ).toBool();
                entry.state.filtered.column
                    = std::max( settings.value( "filteredColumn" ).toInt(), 0 );
                files_.push_back( std::move( entry ) );
            }
            settings.endArray();
        }
        else {
            LOG_ERROR << "Unknown version of frozen columns, ignoring it...";
        }
        settings.endGroup();
    }
}
