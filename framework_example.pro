QT       += core gui opengl openglwidgets

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    controllers/control_module.cpp \
    explorer/explorer_module.cpp \
    main.cpp \
    mainwindow.cpp \
    graphics/opencv_module.cpp \
    PCL_components/pcl_module.cpp \
    ui/properties_module.cpp \
    vtk/vtk_module.cpp \
    PCL_components/pointcloudviewer.cpp

HEADERS += \
    mainwindow.h \
    PCL_components/pointcloudviewer.h

FORMS += \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

# AVX
QMAKE_CXXFLAGS += /arch:AVX

INCLUDEPATH += $(PCL_ROOT)/include/pcl-1.15 \
               $(PCL_ROOT)/include/pcl-1.15/pcl \
               $(PCL_ROOT)/3rdParty/Boost/include/boost-1_87 \
               $(PCL_ROOT)/3rdParty/Eigen/include/eigen3 \
               $(PCL_ROOT)/3rdParty/FLANN/include \
               $(PCL_ROOT)/3rdParty/OpenNI2/Include \
               $(PCL_ROOT)/3rdParty/Qhull/include \
               $(PCL_ROOT)/3rdParty/VTK/include/vtk-9.4

win32:CONFIG(debug,debug|release){

LIBS += -L$(PCL_ROOT)/lib\
#        -lpcl_appsd\
        -lpcl_commond\
        -lpcl_featuresd\
        -lpcl_filtersd\
        -lpcl_iod\
        -lpcl_io_plyd\
        -lpcl_kdtreed\
        -lpcl_keypointsd\
        -lpcl_mld\
        -lpcl_octreed\
        -lpcl_outofcored\
        -lpcl_peopled\
        -lpcl_recognitiond\
        -lpcl_registrationd\
        -lpcl_sample_consensusd\
        -lpcl_searchd\
        -lpcl_segmentationd\
#        -lpcl_simulationd\
        -lpcl_stereod\
        -lpcl_surfaced\
        -lpcl_trackingd\
        -lpcl_visualizationd\

LIBS += -L$(PCL_ROOT)/3rdParty/Boost/lib\
        -llibboost_atomic-vc143-mt-gd-x64-1_87\
        -llibboost_chrono-vc143-mt-gd-x64-1_87\
        -llibboost_container-vc143-mt-gd-x64-1_87\
        -llibboost_context-vc143-mt-gd-x64-1_87\
        -llibboost_coroutine-vc143-mt-gd-x64-1_87\
        -llibboost_date_time-vc143-mt-gd-x64-1_87\
        -llibboost_exception-vc143-mt-gd-x64-1_87\
        -llibboost_filesystem-vc143-mt-gd-x64-1_87\
        -llibboost_graph-vc143-mt-gd-x64-1_87\
        -llibboost_iostreams-vc143-mt-gd-x64-1_87\
        -llibboost_locale-vc143-mt-gd-x64-1_87\
        -llibboost_log-vc143-mt-gd-x64-1_87\
        -llibboost_log_setup-vc143-mt-gd-x64-1_87\
        -llibboost_math_c99-vc143-mt-gd-x64-1_87\
        -llibboost_math_c99f-vc143-mt-gd-x64-1_87\
        -llibboost_math_c99l-vc143-mt-gd-x64-1_87\
        -llibboost_math_tr1-vc143-mt-gd-x64-1_87\
        -llibboost_math_tr1f-vc143-mt-gd-x64-1_87\
        -llibboost_math_tr1l-vc143-mt-gd-x64-1_87\
        -llibboost_mpi-vc143-mt-gd-x64-1_87\
        -llibboost_prg_exec_monitor-vc143-mt-gd-x64-1_87\
        -llibboost_program_options-vc143-mt-gd-x64-1_87\
        -llibboost_random-vc143-mt-gd-x64-1_87\
        -llibboost_regex-vc143-mt-gd-x64-1_87\
        -llibboost_serialization-vc143-mt-gd-x64-1_87\
        -llibboost_system-vc143-mt-gd-x64-1_87\
        -llibboost_test_exec_monitor-vc143-mt-gd-x64-1_87\
        -llibboost_thread-vc143-mt-gd-x64-1_87\
        -llibboost_timer-vc143-mt-gd-x64-1_87\
        -llibboost_unit_test_framework-vc143-mt-gd-x64-1_87\
        -llibboost_wave-vc143-mt-gd-x64-1_87\
        -llibboost_wserialization-vc143-mt-gd-x64-1_87

LIBS += -L$(PCL_ROOT)/3rdParty/FLANN/lib\
        -lflann-gd\
        -lflann_cpp_s-gd\
        -lflann_s-gd

LIBS += -L$(PCL_ROOT)/3rdParty/OpenNI2/Lib\
        -lOpenNI2

LIBS += -L$(PCL_ROOT)/3rdParty/Qhull/lib\
        -lqhullcpp_d\
        -lqhullstatic_d\
        -lqhullstatic_rd\
        -lqhull_rd

LIBS += -L$(PCL_ROOT)/3rdParty/VTK/lib\
        -lvtkChartsCore-9.4-gd\
        -lvtkCommonColor-9.4-gd\
        -lvtkCommonComputationalGeometry-9.4-gd\
        -lvtkCommonCore-9.4-gd\
        -lvtkCommonDataModel-9.4-gd\
        -lvtkCommonExecutionModel-9.4-gd\
        -lvtkCommonMath-9.4-gd\
        -lvtkCommonMisc-9.4-gd\
        -lvtkCommonSystem-9.4-gd\
        -lvtkCommonTransforms-9.4-gd\
        -lvtkDICOMParser-9.4-gd\
        -lvtkDomainsChemistry-9.4-gd\
        -lvtkDomainsChemistryOpenGL2-9.4-gd\
        -lvtkexodusII-9.4-gd\
        -lvtkexpat-9.4-gd\
        -lvtkFiltersAMR-9.4-gd\
        -lvtkFiltersCore-9.4-gd\
        -lvtkFiltersExtraction-9.4-gd\
        -lvtkFiltersFlowPaths-9.4-gd\
        -lvtkFiltersGeneral-9.4-gd\
        -lvtkFiltersGeneric-9.4-gd\
        -lvtkFiltersGeometry-9.4-gd\
        -lvtkFiltersHybrid-9.4-gd\
        -lvtkFiltersHyperTree-9.4-gd\
        -lvtkFiltersImaging-9.4-gd\
        -lvtkFiltersModeling-9.4-gd\
        -lvtkFiltersParallel-9.4-gd\
        -lvtkFiltersParallelImaging-9.4-gd\
        -lvtkFiltersProgrammable-9.4-gd\
        -lvtkFiltersSelection-9.4-gd\
        -lvtkFiltersSMP-9.4-gd\
        -lvtkFiltersSources-9.4-gd\
        -lvtkFiltersStatistics-9.4-gd\
        -lvtkFiltersTexture-9.4-gd\
        -lvtkFiltersVerdict-9.4-gd\
        -lvtkfreetype-9.4-gd\
        -lvtkGeovisCore-9.4-gd\
        -lvtkglad-9.4-gd\
        -lvtkgl2ps-9.4-gd\
        -lvtkGUISupportQt-9.4-gd\
        -lvtkGUISupportQtSQL-9.4-gd\
        -lvtkhdf5-9.4-gd\
        -lvtkhdf5_hl-9.4-gd\
        -lvtkImagingColor-9.4-gd\
        -lvtkImagingCore-9.4-gd\
        -lvtkImagingFourier-9.4-gd\
        -lvtkImagingGeneral-9.4-gd\
        -lvtkImagingHybrid-9.4-gd\
        -lvtkImagingMath-9.4-gd\
        -lvtkImagingMorphological-9.4-gd\
        -lvtkImagingSources-9.4-gd\
        -lvtkImagingStatistics-9.4-gd\
        -lvtkImagingStencil-9.4-gd\
        -lvtkInfovisCore-9.4-gd\
        -lvtkInfovisLayout-9.4-gd\
        -lvtkInteractionImage-9.4-gd\
        -lvtkInteractionStyle-9.4-gd\
        -lvtkInteractionWidgets-9.4-gd\
        -lvtkIOAMR-9.4-gd\
        -lvtkIOCore-9.4-gd\
        -lvtkIOEnSight-9.4-gd\
        -lvtkIOExodus-9.4-gd\
        -lvtkIOExport-9.4-gd\
        -lvtkIOGeometry-9.4-gd\
        -lvtkIOImage-9.4-gd\
        -lvtkIOImport-9.4-gd\
        -lvtkIOInfovis-9.4-gd\
        -lvtkIOLegacy-9.4-gd\
        -lvtkIOLSDyna-9.4-gd\
        -lvtkIOMINC-9.4-gd\
        -lvtkIOMovie-9.4-gd\
        -lvtkIONetCDF-9.4-gd\
        -lvtkIOParallel-9.4-gd\
        -lvtkIOParallelXML-9.4-gd\
        -lvtkIOPLY-9.4-gd\
        -lvtkIOSQL-9.4-gd\
        -lvtkIOVideo-9.4-gd\
        -lvtkIOXML-9.4-gd\
        -lvtkIOXMLParser-9.4-gd\
        -lvtkjpeg-9.4-gd\
        -lvtkjsoncpp-9.4-gd\
        -lvtklibxml2-9.4-gd\
        -lvtkmetaio-9.4-gd\
        -lvtknetcdf-9.4-gd\
        -lvtkogg-9.4-gd\
        -lvtkParallelCore-9.4-gd\
        -lvtkpng-9.4-gd\
        -lvtkpugixml-9.4-gd\
        -lvtkRenderingAnnotation-9.4-gd\
        -lvtkRenderingContext2D-9.4-gd\
        -lvtkRenderingContextOpenGL2-9.4-gd\
        -lvtkRenderingCore-9.4-gd\
        -lvtkRenderingFreeType-9.4-gd\
        -lvtkRenderingImage-9.4-gd\
        -lvtkRenderingLabel-9.4-gd\
        -lvtkRenderingLOD-9.4-gd\
        -lvtkRenderingOpenGL2-9.4-gd\
        -lvtkRenderingQt-9.4-gd\
        -lvtkRenderingVolume-9.4-gd\
        -lvtkRenderingVolumeOpenGL2-9.4-gd\
        -lvtksqlite-9.4-gd\
        -lvtksys-9.4-gd\
        -lvtktiff-9.4-gd\
        -lvtkverdict-9.4-gd\
        -lvtkViewsContext2D-9.4-gd\
        -lvtkViewsCore-9.4-gd\
        -lvtkViewsInfovis-9.4-gd\
        -lvtkViewsQt-9.4-gd\
        -lvtkzlib-9.4-gd


LIBS += -L$(OPENCV_DIR)/install/x64/vc17/lib \
        -lopencv_calib3d4120d \
        -lopencv_core4120d \
        -lopencv_dnn4120d \
        -lopencv_features2d4120d \
        -lopencv_flann4120d \
        -lopencv_gapi4120d \
        -lopencv_highgui4120d \
        -lopencv_imgcodecs4120d \
        -lopencv_imgproc4120d \
        -lopencv_ml4120d \
        -lopencv_objdetect4120d \
        -lopencv_photo4120d \
        -lopencv_stitching4120d \
        -lopencv_video4120d \
        -lopencv_videoio4120d
}
INCLUDEPATH += $(OPENCV_DIR)/install/include
DEPENDPATH += $(OPENCV_DIR)/install/include

win32:CONFIG(release,debug|release)
{
LIBS += -L$(PCL_ROOT)/lib \
-lpcl_common \
-lpcl_features \
-lpcl_filters \
-lpcl_io \
-lpcl_io_ply \
-lpcl_kdtree \
-lpcl_keypoints \
-lpcl_ml \
-lpcl_octree \
-lpcl_outofcore \
-lpcl_people \
-lpcl_recognition \
-lpcl_registration \
-lpcl_sample_consensus \
-lpcl_search \
-lpcl_segmentation \
-lpcl_stereo \
-lpcl_surface \
-lpcl_tracking \
-lpcl_visualization

LIBS += -L$(PCL_ROOT)/3rdParty/Boost/lib \
        -llibboost_atomic-vc143-mt-x64-1_87 \
        -llibboost_chrono-vc143-mt-x64-1_87 \
        -llibboost_container-vc143-mt-x64-1_87 \
        -llibboost_context-vc143-mt-x64-1_87 \
        -llibboost_coroutine-vc143-mt-x64-1_87 \
        -llibboost_date_time-vc143-mt-x64-1_87 \
        -llibboost_exception-vc143-mt-x64-1_87 \
        -llibboost_filesystem-vc143-mt-x64-1_87 \
        -llibboost_graph-vc143-mt-x64-1_87 \
        -llibboost_iostreams-vc143-mt-x64-1_87 \
        -llibboost_locale-vc143-mt-x64-1_87 \
        -llibboost_log-vc143-mt-x64-1_87 \
        -llibboost_log_setup-vc143-mt-x64-1_87 \
        -llibboost_math_c99-vc143-mt-x64-1_87 \
        -llibboost_math_c99f-vc143-mt-x64-1_87 \
        -llibboost_math_c99l-vc143-mt-x64-1_87 \
        -llibboost_math_tr1-vc143-mt-x64-1_87 \
        -llibboost_math_tr1f-vc143-mt-x64-1_87 \
        -llibboost_math_tr1l-vc143-mt-x64-1_87 \
        -llibboost_mpi-vc143-mt-x64-1_87 \
        -llibboost_prg_exec_monitor-vc143-mt-x64-1_87 \
        -llibboost_program_options-vc143-mt-x64-1_87 \
        -llibboost_random-vc143-mt-x64-1_87 \
        -llibboost_regex-vc143-mt-x64-1_87 \
        -llibboost_serialization-vc143-mt-x64-1_87 \
        -llibboost_system-vc143-mt-x64-1_87 \
        -llibboost_test_exec_monitor-vc143-mt-x64-1_87 \
        -llibboost_thread-vc143-mt-x64-1_87 \
        -llibboost_timer-vc143-mt-x64-1_87 \
        -llibboost_unit_test_framework-vc143-mt-x64-1_87 \
        -llibboost_wave-vc143-mt-x64-1_87 \
        -llibboost_wserialization-vc143-mt-x64-1_87
LIBS += -L$(PCL_ROOT)/3rdParty/FLANN/lib \
        -lflann \
        -lflann_cpp_s \
        -lflann_s
LIBS += -L$(PCL_ROOT)/3rdParty/OpenNI2/Lib \
        -lOpenNI2
LIBS += -L$(PCL_ROOT)/3rdParty/Qhull/lib \
        -lqhullcpp \
        -lqhullstatic \
        -lqhullstatic_r \
        -lqhull_r
LIBS += -L$(PCL_ROOT)/3rdParty/VTK/lib \
        -lvtkChartsCore-9.4 \
        -lvtkCommonColor-9.4 \
        -lvtkCommonComputationalGeometry-9.4 \
        -lvtkCommonCore-9.4 \
        -lvtkCommonDataModel-9.4 \
        -lvtkCommonExecutionModel-9.4 \
        -lvtkCommonMath-9.4 \
        -lvtkCommonMisc-9.4 \
        -lvtkCommonSystem-9.4 \
        -lvtkCommonTransforms-9.4 \
        -lvtkDICOMParser-9.4 \
        -lvtkDomainsChemistry-9.4 \
        -lvtkDomainsChemistryOpenGL2-9.4 \
        -lvtkexodusII-9.4 \
        -lvtkexpat-9.4 \
        -lvtkFiltersAMR-9.4 \
        -lvtkFiltersCore-9.4 \
        -lvtkFiltersExtraction-9.4 \
        -lvtkFiltersFlowPaths-9.4 \
        -lvtkFiltersGeneral-9.4 \
        -lvtkFiltersGeneric-9.4 \
        -lvtkFiltersGeometry-9.4 \
        -lvtkFiltersHybrid-9.4 \
        -lvtkFiltersHyperTree-9.4 \
        -lvtkFiltersImaging-9.4 \
        -lvtkFiltersModeling-9.4 \
        -lvtkFiltersParallel-9.4 \
        -lvtkFiltersParallelImaging-9.4 \
        -lvtkFiltersProgrammable-9.4 \
        -lvtkFiltersSelection-9.4 \
        -lvtkFiltersSMP-9.4 \
        -lvtkFiltersSources-9.4 \
        -lvtkFiltersStatistics-9.4 \
        -lvtkFiltersTexture-9.4 \
        -lvtkFiltersVerdict-9.4 \
        -lvtkfreetype-9.4 \
        -lvtkGeovisCore-9.4 \
        -lvtkglad-9.4 \
        -lvtkgl2ps-9.4 \
        -lvtkGUISupportQt-9.4 \
        -lvtkGUISupportQtSQL-9.4 \
        -lvtkhdf5-9.4 \
        -lvtkhdf5_hl-9.4 \
        -lvtkImagingColor-9.4 \
        -lvtkImagingCore-9.4 \
        -lvtkImagingFourier-9.4 \
        -lvtkImagingGeneral-9.4 \
        -lvtkImagingHybrid-9.4 \
        -lvtkImagingMath-9.4 \
        -lvtkImagingMorphological-9.4 \
        -lvtkImagingSources-9.4 \
        -lvtkImagingStatistics-9.4 \
        -lvtkImagingStencil-9.4 \
        -lvtkInfovisCore-9.4 \
        -lvtkInfovisLayout-9.4 \
        -lvtkInteractionImage-9.4 \
        -lvtkInteractionStyle-9.4 \
        -lvtkInteractionWidgets-9.4 \
        -lvtkIOAMR-9.4 \
        -lvtkIOCore-9.4 \
        -lvtkIOEnSight-9.4 \
        -lvtkIOExodus-9.4 \
        -lvtkIOExport-9.4 \
        -lvtkIOGeometry-9.4 \
        -lvtkIOImage-9.4 \
        -lvtkIOImport-9.4 \
        -lvtkIOInfovis-9.4 \
        -lvtkIOLegacy-9.4 \
        -lvtkIOLSDyna-9.4 \
        -lvtkIOMINC-9.4 \
        -lvtkIOMovie-9.4 \
        -lvtkIONetCDF-9.4 \
        -lvtkIOParallel-9.4 \
        -lvtkIOParallelXML-9.4 \
        -lvtkIOPLY-9.4 \
        -lvtkIOSQL-9.4 \
        -lvtkIOVideo-9.4 \
        -lvtkIOXML-9.4 \
        -lvtkIOXMLParser-9.4 \
        -lvtkjpeg-9.4 \
        -lvtkjsoncpp-9.4 \
        -lvtklibxml2-9.4 \
        -lvtkmetaio-9.4 \
        -lvtknetcdf-9.4 \
        -lvtkogg-9.4 \
        -lvtkParallelCore-9.4 \
        -lvtkpng-9.4 \
        -lvtkpugixml-9.4 \
        -lvtkRenderingAnnotation-9.4 \
        -lvtkRenderingContext2D-9.4 \
        -lvtkRenderingContextOpenGL2-9.4 \
        -lvtkRenderingCore-9.4 \
        -lvtkRenderingFreeType-9.4 \
        -lvtkRenderingImage-9.4 \
        -lvtkRenderingLabel-9.4 \
        -lvtkRenderingLOD-9.4 \
        -lvtkRenderingOpenGL2-9.4 \
        -lvtkRenderingQt-9.4 \
        -lvtkRenderingVolume-9.4 \
        -lvtkRenderingVolumeOpenGL2-9.4 \
        -lvtksqlite-9.4 \
        -lvtksys-9.4 \
        -lvtktiff-9.4 \
        -lvtkverdict-9.4 \
        -lvtkViewsContext2D-9.4 \
        -lvtkViewsCore-9.4 \
        -lvtkViewsInfovis-9.4 \
        -lvtkViewsQt-9.4 \
        -lvtkzlib-9.4
LIBS += -L$(OPENCV_DIR)/install/x64/vc17/lib \
        -lopencv_calib3d4120 \
        -lopencv_core4120 \
        -lopencv_dnn4120 \
        -lopencv_features2d4120 \
        -lopencv_flann4120 \
        -lopencv_gapi4120 \
        -lopencv_highgui4120 \
        -lopencv_imgcodecs4120 \
        -lopencv_imgproc4120 \
        -lopencv_ml4120 \
        -lopencv_objdetect4120 \
        -lopencv_photo4120 \
        -lopencv_stitching4120 \
        -lopencv_video4120 \
        -lopencv_videoio4120

}
