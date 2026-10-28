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

#ifndef FROZENCOLUMNS_H
#define FROZENCOLUMNS_H

#include <QString>

#include "containers.h"
#include "persistable.h"

// Remember the frozen columns of the main and filtered views for each file path
class FrozenColumns final : public Persistable<FrozenColumns, session_settings> {
  public:
    struct ViewState {
        bool enabled = false;
        int column = 0;
    };

    struct FileState {
        ViewState main;
        ViewState filtered;
    };

    static const char* persistableName()
    {
        return "FrozenColumns";
    }

    // Returns the stored state for this file (all disabled if none)
    FileState fileState( const QString& path ) const;
    void setFileState( const QString& path, const FileState& state );

    void saveToStorage( QSettings& settings ) const;
    void retrieveFromStorage( QSettings& settings );

  private:
    static constexpr int FROZENCOLUMNS_VERSION = 1;
    static constexpr int MAX_FILES = 500;

    struct Entry {
        QString path;
        FileState state;
    };

    // Most recently changed first
    klogg::vector<Entry> files_;
};

#endif
