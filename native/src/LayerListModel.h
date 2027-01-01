/*
 * LayerListModel.h — QAbstractListModel over the loaded feature-collection
 * files (GPlates' "loaded files" panel equivalent, presented Krita-docker style).
 */
#ifndef GPLATES_MOBILE_LAYERLISTMODEL_H
#define GPLATES_MOBILE_LAYERLISTMODEL_H

#include <QAbstractListModel>

#include "file-io/File.h"

namespace GPlatesMobile {

class LayerListModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Roles
    {
        NameRole = Qt::DisplayRole,
        FileNameRole = Qt::UserRole + 1,
        RoleRole,        // "reconstruction" | "geometry"
        FeatureCountRole,
    };

    explicit LayerListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    /** Rebuild from the app's loaded files (called after loading/clearing). */
    void reloadFrom(const std::vector<GPlatesFileIO::File::non_null_ptr_type> &files);

private:
    struct Entry
    {
        QString name;
        QString fileName;
        QString role;
        int featureCount = 0;
    };
    std::vector<Entry> m_entries;
};

} // namespace GPlatesMobile

#endif // GPLATES_MOBILE_LAYERLISTMODEL_H
