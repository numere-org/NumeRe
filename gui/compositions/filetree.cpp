/*****************************************************************************
    NumeRe: Framework fuer Numerische Rechnungen
    Copyright (C) 2017  Erik Haenel et al.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
******************************************************************************/

#include "filetree.hpp"
#include "../stringconv.hpp"
#include "../controls/treedata.hpp"
#include "../globals.hpp"
#include "../../kernel/core/io/logger.hpp"



/////////////////////////////////////////////////
/// \brief This member function is used to
/// highlight the item below the mouse during a
/// drag-drop operation.
///
/// \param itemToHighLight const wxTreeItemId&
/// \return void
///
/////////////////////////////////////////////////
void FileTree::SetDnDHighlight(const wxTreeItemId& itemToHighLight)
{
    if (itemToHighLight == m_currentHighLight)
        return;

    if (m_currentHighLight.IsOk())
    {
        SetItemDropHighlight(m_currentHighLight, false);
        m_currentHighLight = wxTreeItemId();
    }
    if (itemToHighLight.IsOk())
    {
        SetItemDropHighlight(itemToHighLight);
        m_currentHighLight = itemToHighLight;
    }
}


/////////////////////////////////////////////////
/// \brief Create a new entry in this tree after
/// it was catched by the FileSystemWatcher.
///
/// \param navigationPath const wxFileName&
/// \param fullPath const wxString&
/// \param imageId int
/// \param folderImageId int
/// \return void
///
/////////////////////////////////////////////////
void FileTree::createEntry(const wxFileName& navigationPath, const wxString& fullPath, int imageId, int folderImageId)
{
    wxTreeItemId rootNode = findOrCreateRootNode(navigationPath, folderImageId);

    bool isDir = wxFileName::DirExists(fullPath);

    if (!ItemHasChildren(rootNode))
    {
        AppendItem(rootNode, navigationPath.GetFullName(), isDir ? folderImageId : imageId, -1, new FileNameTreeData(fullPath, isDir));
        return;
    }

    wxTreeItemIdValue cookie;
    wxTreeItemId child = GetFirstChild(rootNode, cookie);

    while (child.IsOk())
    {
        FileNameTreeData* data = static_cast<FileNameTreeData*>(GetItemData(child));

        if (!isDir && data->isDir)
        {
            child = GetNextSibling(child);
            continue;
        }

        if (GetItemText(child).Lower() >= navigationPath.GetFullName().Lower() || (isDir && !data->isDir))
            break;

        child = GetNextSibling(child);
    }

    if (!child.IsOk())
    {
        // Enter here: last entry and we wanted to insert a file/dir or last entry and only directories
        AppendItem(rootNode, navigationPath.GetFullName(), isDir ? folderImageId : imageId, -1, new FileNameTreeData(fullPath, isDir));
    }
    else if (GetItemText(child).Lower() > navigationPath.GetFullName().Lower() || isDir != static_cast<FileNameTreeData*>(GetItemData(child))->isDir)
    {
        wxTreeItemId prev = GetPrevSibling(child);
        FileNameTreeData* data = new FileNameTreeData(fullPath, isDir);

        if (prev.IsOk())
            // Either directly after correct entry or at the end of the section
            InsertItem(rootNode, prev, navigationPath.GetFullName(), isDir ? folderImageId : imageId, -1, data);
        else
            // No directory, when searching for dirs, or at the start of files and dirs
            PrependItem(rootNode, navigationPath.GetFullName(), isDir ? folderImageId : imageId, -1, data);
    }
}


/////////////////////////////////////////////////
/// \brief Rename an entry in this tree after it
/// was catched by the FileSystemWatcher.
///
/// \param navigationPath const wxFileName&
/// \param newNavigationPath const wxFileName&
/// \param fullNewPath const wxString&
/// \param imageId int
/// \param folderImageId int
/// \return void
///
/////////////////////////////////////////////////
void FileTree::renameEntry(const wxFileName& navigationPath, const wxFileName& newNavigationPath, const wxString& fullNewPath, int imageId, int folderImageId)
{
    // Renaming is implemented by deleting first and creating somewhere else afterwards
    deleteEntry(navigationPath);
    createEntry(newNavigationPath, fullNewPath, imageId, folderImageId);
}


/////////////////////////////////////////////////
/// \brief Delete an entry in this tree after it
/// was catched by the FileSystemWatcher.
///
/// \param navigationPath const wxFileName&
/// \return void
///
/////////////////////////////////////////////////
void FileTree::deleteEntry(const wxFileName& navigationPath)
{
    wxTreeItemId rootNode = findOrCreateRootNode(navigationPath, -1);

    wxTreeItemIdValue cookie;
    wxTreeItemId child = GetFirstChild(rootNode, cookie);

    while (child.IsOk() && GetItemText(child) != navigationPath.GetFullName())
    {
        child = GetNextSibling(child);
    }

    if (child.IsOk() && GetItemText(child) == navigationPath.GetFullName())
        Delete(child);
}


/////////////////////////////////////////////////
/// \brief Simple helper function to simulate a
/// dedicated method for getting a subpath of a
/// path.
///
/// \param path wxFileName
/// \param pathLen size_t
/// \return wxString
///
/////////////////////////////////////////////////
static wxString subPath(wxFileName path, size_t pathLen)
{
    while (path.GetDirCount() > pathLen)
    {
        path.RemoveLastDir();
    }

    return path.GetFullPath();
}


/////////////////////////////////////////////////
/// \brief Finds or creates the path to the root
/// node in the current tree.
///
/// \param path const wxFileName&
/// \param folderImageId int
/// \return wxTreeItemId
///
/////////////////////////////////////////////////
wxTreeItemId FileTree::findOrCreateRootNode(const wxFileName& path, int folderImageId)
{
    const wxArrayString& directories = path.GetDirs();
    wxTreeItemId item = GetRootItem();

    // We need to find the correct root path to extract the
    // real root path component
    wxString realRootPath;

    wxTreeItemIdValue value;
    wxTreeItemId rootPath = GetFirstChild(item, value);

    while (rootPath.IsOk())
    {
        if (GetItemText(rootPath).Lower() == directories[0].Lower())
        {
            realRootPath = GetItemText(rootPath);
            break;
        }

        rootPath = GetNextSibling(rootPath);
    }

    // Create or find all intermediate path elements in the current tree
    for (size_t i = 0; i < directories.size(); i++)
    {
        wxString currentPath = subPath(path, i+1);
        currentPath.Replace(directories[0], realRootPath, false);

        if (!ItemHasChildren(item))
        {
            item = AppendItem(item, directories[i], folderImageId, -1, new FileNameTreeData(currentPath, true));
            g_logger.info("Appended " + wxToUtf8(directories[i]));
            continue;
        }

        wxTreeItemIdValue cookie;
        wxTreeItemId child = GetFirstChild(item, cookie);

        while (child.IsOk()
               && GetItemText(child).Lower() < directories[i].Lower()
               && static_cast<FileNameTreeData*>(GetItemData(child))->isDir)
        {
            child = GetNextSibling(child);
        }

        if (!child.IsOk())
        {
            // This point can only be reached, if there are only folders in this branch
            item = AppendItem(item, directories[i], folderImageId, -1, new FileNameTreeData(currentPath, true));
            g_logger.info("Appended " + wxToUtf8(directories[i]));
        }
        else if (GetItemText(child).Lower() == directories[i].Lower() && static_cast<FileNameTreeData*>(GetItemData(child))->isDir)
            item = child;
        else if (GetItemText(child).Lower() > directories[i].Lower() || !static_cast<FileNameTreeData*>(GetItemData(child))->isDir)
        {
            wxTreeItemId prev = GetPrevSibling(child);
            FileNameTreeData* data = new FileNameTreeData(currentPath, true);

            if (prev.IsOk())
                // is either directly after a smaller directory or after the last directory
                item = InsertItem(item, prev, directories[i], folderImageId, -1, data);
            else
                // No directory at all or first directory is lexicographically greater
                item = PrependItem(item, directories[i], folderImageId, -1, data);

            g_logger.info("Inserted " + wxToUtf8(directories[i]));
        }
    }

    g_logger.info("Root node at " + wxToUtf8(GetItemText(item)));

    return item;
}


