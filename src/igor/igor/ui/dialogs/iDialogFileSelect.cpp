// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/ui/dialogs/iDialogFileSelect.h>

#include <igor/ui/dialogs/iDialog.h>
#include <igor/ui/iWidgetManager.h>
#include <igor/ui/widgets/iWidgetLabel.h>
#include <igor/ui/widgets/iWidgetButton.h>
#include <igor/ui/layouts/iWidgetGridLayout.h>
#include <igor/ui/widgets/iWidgetSpacer.h>
#include <igor/ui/widgets/iWidgetLineTextEdit.h>
#include <igor/ui/widgets/iWidgetScroll.h>
#include <igor/ui/widgets/iWidgetPicture.h>
#include <igor/resources/iResourceManager.h>

#include <iaux/system/iaConsole.h>
#include <iaux/system/iaFile.h>
#include <iaux/system/iaPath.h>
using namespace iaux;

namespace igor
{

    iDialogFileSelect::iDialogFileSelect(const iWidgetPtr parent)
        : iDialog(iWidgetType::iDialogFileSelect, parent)
    {
        setMinWidth(600);
        setMinHeight(370);

        setResizeable(false);
        setMoveable(true);
        setAcceptESCToClose(true);
    }

    void iDialogFileSelect::open(iDialogCloseDelegate dialogCloseDelegate, iFileDialogPurpose purpose, const iaString &path, const std::vector<iaString> &extensions)
    {
        setExtensionsFilter(extensions);

        iDialog::open(dialogCloseDelegate, true);

        _purpose = purpose;
        onInitUI();

        if (iaPath::isFile(path))
        {
            iaPath path(path);
            _filename = path.getName();
            _directory = path.getParentPath();
        }
        else if (iaPath::isDirectory(path))
        {
            _filename = "";
            _directory = path;
        }
        else if (purpose == iFileDialogPurpose::Save &&
                 !path.isEmpty() &&
                 iaPath::isDirectory(iaPath::getParentPath(iaPath::fixPath(path))))
        {
            const iaString fixedPath = iaPath::fixPath(path);
            _filename = iaPath::getName(fixedPath);
            _directory = iaPath::getParentPath(fixedPath);
        }
        else
        {
            if (!path.isEmpty())
            {
                _filename = "";
                _directory = iaPath::fixPath(path);

                if (!iaPath::isDirectory(_directory))
                {
                    _directory = iaPath::getCurrentDirectory();
                }
            }
            else
            {
                _filename = "";
                _directory = iaPath::getCurrentDirectory();
            }
        }

        updateFileDir();

        setEnabled();
        setVisible();

        updateFileGrid();
    }

    iFileDialogPurpose iDialogFileSelect::getPurpose() const
    {
        return _purpose;
    }

    void iDialogFileSelect::onInitUI()
    {
        clearChildren();

        setHorizontalAlignment(iHorizontalAlignment::Center);
        setVerticalAlignment(iVerticalAlignment::Center);

        iWidgetGridLayoutPtr grid = new iWidgetGridLayout(this);
        grid->setVerticalAlignment(iVerticalAlignment::Stretch);
        grid->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        grid->setBorder(4);
        grid->setCellSpacing(4);
        grid->appendRows(3);
        grid->setStretchRow(1);

        _pathEdit = new iWidgetLineTextEdit();
        _pathEdit->setWriteProtected(false);
        _pathEdit->setChangeEventOnEnterAndLostFocus();
        _pathEdit->setMaxTextLength(1024);
        _pathEdit->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        _pathEdit->setVerticalAlignment(iVerticalAlignment::Top);
        _pathEdit->getChangeEvent().add(iChangeDelegate(this, &iDialogFileSelect::onPathEditChange));
        grid->addWidget(_pathEdit, 0, 0);

        _scroll = new iWidgetScroll();
        grid->addWidget(_scroll, 0, 1);

        _fileGrid = new iWidgetGridLayout(_scroll);
        _fileGrid->setHorizontalAlignment(iHorizontalAlignment::Left);
        _fileGrid->setVerticalAlignment(iVerticalAlignment::Top);
        _fileGrid->setSelectMode(iSelectionMode::Cell);
        _fileGrid->getDoubleClickEvent().add(iDoubleClickDelegate(this, &iDialogFileSelect::onDoubleClick));

        if (_purpose != iFileDialogPurpose::SelectFolder)
        {
            iWidgetGridLayoutPtr filenameGrid = new iWidgetGridLayout();
            filenameGrid->setHorizontalAlignment(iHorizontalAlignment::Right);
            filenameGrid->setVerticalAlignment(iVerticalAlignment::Bottom);
            filenameGrid->appendColumns(1);
            filenameGrid->setCellSpacing(4);
            grid->addWidget(filenameGrid, 0, 2);

            iWidgetLabelPtr filenameLabel = new iWidgetLabel();
            filenameLabel->setHorizontalAlignment(iHorizontalAlignment::Right);
            filenameLabel->setText("File name:");
            filenameGrid->addWidget(filenameLabel, 0, 0);

            _filenameEdit = new iWidgetLineTextEdit();
            _filenameEdit->setMinWidth(300);
            _filenameEdit->setWriteProtected(false);
            _filenameEdit->setChangeEventOnEnterAndLostFocus();
            _filenameEdit->setMaxTextLength(256);
            _filenameEdit->setHorizontalAlignment(iHorizontalAlignment::Left);
            _filenameEdit->setVerticalAlignment(iVerticalAlignment::Top);
            _filenameEdit->getChangeEvent().add(iChangeDelegate(this, &iDialogFileSelect::onFilenameEditChange));
            filenameGrid->addWidget(_filenameEdit, 1, 0);
        }

        iWidgetGridLayoutPtr buttonGrid = new iWidgetGridLayout();
        buttonGrid->setHorizontalAlignment(iHorizontalAlignment::Right);
        buttonGrid->setVerticalAlignment(iVerticalAlignment::Bottom);
        buttonGrid->appendColumns(1);
        buttonGrid->setCellSpacing(4);
        grid->addWidget(buttonGrid, 0, 3);

        iWidgetButtonPtr okButton = new iWidgetButton();
        okButton->getClickEvent().add(iClickDelegate(this, &iDialogFileSelect::onOK));
        buttonGrid->addWidget(okButton, 0, 0);

        iWidgetButtonPtr cancelButton = new iWidgetButton();
        cancelButton->setText("Cancel");
        cancelButton->getClickEvent().add(iClickDelegate(this, &iDialogFileSelect::onCancel));
        buttonGrid->addWidget(cancelButton, 1, 0);

        switch (_purpose)
        {
        case iFileDialogPurpose::Load:
            setTitle("Load File");
            okButton->setText("Load");
            break;

        case iFileDialogPurpose::Save:
            setTitle("Save File");
            okButton->setText("Save");
            break;

        case iFileDialogPurpose::SelectFolder:
            setTitle("Select Folder");
            okButton->setText("Select");
            break;
        }
    }

    const iaString &iDialogFileSelect::getDirectory() const
    {
        return _directory;
    }

    const iaString &iDialogFileSelect::getFilename() const
    {
        return _filename;
    }

    iaString iDialogFileSelect::getFullPath()
    {
        if (_filename.isEmpty())
        {
            return iaPath::fixPath(_directory);
        }

        return iaPath::fixPath(_directory + IGOR_PATHSEPARATOR + _filename);
    }

    void iDialogFileSelect::updateFileDir()
    {
        if (iaPath::isFile(_filename))
        {
            iaPath path(_filename);
            _directory = path.getParentPath();
            _filename = path.getName();
        }
        else if (iaPath::isFile(_directory))
        {
            iaPath path(_directory);
            _directory = path.getParentPath();
            _filename = path.getName();
        }

        _pathEdit->setText(_directory);

        if (_filenameEdit != nullptr)
        {
            _filenameEdit->setText(_filename);
        }
    }

    bool iDialogFileSelect::filterExtension(const iaString &filename)
    {
        if (_extensions.empty())
        {
            return true;
        }

        const iaFile file(filename);
        const iaString fileExt = file.getExtension();

        for (const auto &extension : _extensions)
        {
            if (fileExt == extension)
            {
                return true;
            }
        }

        return false;
    }

    void iDialogFileSelect::updateFileGrid()
    {
        const uint32 rowCount = 12;

        clearFileGrid();

        _fileGrid->appendRows(rowCount - 1);

        int32 index = 0;
        iaPath directory(_directory);
        auto directories = directory.getDirectories();
        auto files = directory.getFiles();

        if (!directory.isRoot())
        {
            addToFileGrid(0, 0, directory.getParentPath(), "..", true);
            index++;
        }

        for (auto iter : directories)
        {
            addToFileGrid(index / rowCount, index % rowCount, iter.getAbsolutePath(), iter.getName(), true);
            index++;
        }

        for (auto iter : files)
        {
            if (!filterExtension(iter.getName()))
            {
                continue;
            }

            addToFileGrid(index / rowCount, index % rowCount, iter.getFullFileName(), iter.getName(), false);
            index++;
        }

        _scroll->setHorizontalScroll(0);
        _scroll->setVerticalScroll(0);
    }

    void iDialogFileSelect::onFilenameEditChange(const iWidgetPtr source)
    {
        if (_filenameEdit == nullptr)
        {
            return;
        }

        _filename = _filenameEdit->getText();

        updateFileDir();

        if (_purpose == iFileDialogPurpose::Load &&
            !_filename.isEmpty())
        {
            setReturnState(iDialogReturnState::Ok);
            close();
        }
    }

    void iDialogFileSelect::onPathEditChange(const iWidgetPtr source)
    {
        _directory = _pathEdit->getText();
        updateFileDir();

        if (_purpose == iFileDialogPurpose::Load &&
            !_filename.isEmpty())
        {
            setReturnState(iDialogReturnState::Ok);
            close();
            return;
        }

        updateFileGrid();
    }

    void iDialogFileSelect::addToFileGrid(int32 col, int32 row, const iaString &path, iaString displayName, bool isFolder)
    {
        if (col >= static_cast<int32>(_fileGrid->getColumnCount()))
        {
            _fileGrid->appendColumns(1);
        }

        iWidgetGridLayout *entry = new iWidgetGridLayout();
        entry->setHorizontalAlignment(iHorizontalAlignment::Left);
        entry->appendColumns(1);

        iWidgetPicture *icon = new iWidgetPicture();
        icon->setMaxSize(24, 24);
        if (isFolder)
        {
            icon->setTexture(iResourceManager::getInstance().loadResource<iTexture>("igor_icon_folder"));
        }
        else
        {
            icon->setTexture(iResourceManager::getInstance().loadResource<iTexture>("igor_icon_file"));
        }
        entry->addWidget(icon, 0, 0);

        iWidgetLabel *label = new iWidgetLabel();
        label->setHorizontalAlignment(iHorizontalAlignment::Left);
        label->setText(displayName);
        entry->addWidget(label, 1, 0);

        _fileGrid->addWidget(entry, col, row, iaString(path));
    }

    void iDialogFileSelect::clearFileGrid()
    {
        if (_fileGrid != nullptr)
        {
            _fileGrid->clear();
        }
    }

    void iDialogFileSelect::onDoubleClick(const iWidgetPtr source)
    {
        if (_fileGrid == nullptr)
        {
            return;
        }

        std::any userData = _fileGrid->getSelectedUserData();
        if (userData.has_value())
        {
            _directory = std::any_cast<iaString>(userData);
            updateFileDir();
            updateFileGrid();
            _fileGrid->unselect();
        }

        if (_purpose == iFileDialogPurpose::Load &&
            !_filename.isEmpty())
        {
            setReturnState(iDialogReturnState::Ok);
            close();
        }
    }

    void iDialogFileSelect::onOK(const iWidgetPtr source)
    {
        setReturnState(iDialogReturnState::Ok);
        close();
    }

    void iDialogFileSelect::onCancel(const iWidgetPtr source)
    {
        setReturnState(iDialogReturnState::Cancel);
        close();
    }

    void iDialogFileSelect::close()
    {
        if (_purpose == iFileDialogPurpose::Load)
        {
            if (!iaPath::exists(getFullPath()))
            {
                setReturnState(iDialogReturnState::Error);
            }
        }

        iDialog::close();
    }

    void iDialogFileSelect::setExtensionsFilter(const std::vector<iaString> &extensions)
    {
        _extensions = extensions;
    }

    const std::vector<iaString> &iDialogFileSelect::getExtensionsFilter() const
    {
        return _extensions;
    }
} // namespace igor