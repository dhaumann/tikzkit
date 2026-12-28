project(qtpropertybrowser)

set(qtpropertybrowser_SOURCES
    qtpropertybrowser.cpp
    qtpropertymanager.cpp
    qteditorfactory.cpp
    qtvariantproperty.cpp
    qttreepropertybrowser.cpp
    qtbuttonpropertybrowser.cpp
    qtgroupboxpropertybrowser.cpp
    qtpropertybrowserutils.cpp
)

set(qtpropertybrowser_RESOURCES qtpropertybrowser.qrc)
qt6_add_resources(qtpropertybrowser_RESOURCES_RCC ${qtpropertybrowser_RESOURCES})

add_library(qtpropertybrowser STATIC
    ${qtpropertybrowser_SOURCES}
    ${qtpropertybrowser_RESOURCES_RCC}
    ${qtpropertybrowser_FORMS_HEADERS}
)

target_compile_features(qtpropertybrowser PRIVATE cxx_std_17)

# static library is linked into the shared library tikzkitui
set_target_properties(qtpropertybrowser PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_link_libraries(qtpropertybrowser
    Qt6::Core
    Qt6::Widgets
)

# kate: indent-width 4; replace-tabs on;
