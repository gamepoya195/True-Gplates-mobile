/*
 * LayerListModel.cpp — loaded-files list model.
 *
 * GPlates is Copyright (C) 2003-2024 The University of Sydney, Australia and
 * other contributors, licensed GPL-2.0. This Android port is likewise GPL-2.0.
 */
#include "LayerListModel.h"

#include "model/FeatureCollectionHandle.h"

namespace GPlatesMobile {

LayerListModel::LayerListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int LayerListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_entries.size());
}

QHash<int, QByteArray> LayerListModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[NameRole] = "name";
    roles[FileNameRole] = "fileName";
    roles[RoleRole] = "role";
    roles[FeatureCountRole] = "featureCount";
    return roles;
}

QVariant LayerListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || size_t(index.row()) >= m_entries.size())
    {
        return QVariant();
    }
    const Entry &e = m_entries[size_t(index.row())];
    switch (role)
    {
    case NameRole: return e.name;
    case FileNameRole: return e.fileName;
    case RoleRole: return e.role;
    case FeatureCountRole: return e.featureCount;
    default: return QVariant();
    }
}

void LayerListModel::reloadFrom(const std::vector<GPlatesFileIO::File::non_null_ptr_type> &files)
{
    beginResetModel();
    m_entries.clear();

    for (const auto &file : files)
    {
        Entry e;
        e.fileName = file->get_file_info().get_qfileinfo().fileName();
        e.name = e.fileName;

        const auto fc = file->get_reference().get_feature_collection();
        int count = 0;
        bool isRotation = false;
        if (fc.is_valid())
        {
            for (auto it = fc->begin(); it != fc->end(); ++it)
            {
                ++count;
                if (!isRotation && it->feature_type().get_name() ==
                    GPlatesModel::FeatureType::create_gpml("TotalReconstructionSequence").get_name())
                {
                    isRotation = true;
                }
            }
        }
        e.featureCount = count;
        e.role = isRotation ? QStringLiteral("reconstruction")
                            : QStringLiteral("geometry");
        m_entries.push_back(std::move(e));
    }
    endResetModel();
}

} // namespace GPlatesMobile
