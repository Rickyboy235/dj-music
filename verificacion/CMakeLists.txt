cmake_minimum_required(VERSION 3.22)
if(POLICY CMP0141)
    cmake_policy(SET CMP0141 NEW)
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,RelWithDebInfo>:Embedded>")
endif()

project(DJMusic VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.17-security
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_gui_app(DJMusic
    PRODUCT_NAME "DJ Music"
    COMPANY_NAME "MiProyecto"
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE)
juce_generate_juce_header(DJMusic)
target_sources(DJMusic PRIVATE
    Source/Main.cpp
    Source/MainComponent.h
    Source/MainComponent.cpp
    Source/PlaylistEditing.cpp
    Source/EffectsProcessor.cpp
    Source/EffectsPanel.cpp
    Source/EffectsSession.cpp
    Source/DJTransitions.cpp
    Source/TransitionsPanel.cpp
    Source/TransitionSession.cpp
    Source/SpatialProcessor.cpp
    Source/SpatialPanel.cpp
    Source/RecordingSession.cpp
    Source/AudioRecorder.cpp
    Source/Session.cpp
    Source/PersonalSession.cpp
    Source/PersonalControls.cpp
    Source/EditableQueuePanel.cpp
    Source/PersonalPlayer.cpp
    Source/ListeningQueue.cpp
    Source/ManagedLibrary.cpp
    Source/StorageSession.cpp
    Source/MusicDiscovery.cpp
    Source/DiscoveryPanel.cpp
    Source/DiscoverySession.cpp
    Source/MusicAnalysis.h
    Source/MusicAnalysis.cpp
    Source/PlaybackQueue.h
    Source/PlaybackQueue.cpp
    Source/RecommendationPanel.h
    Source/RecommendationPanel.cpp
    Source/Deck.h
    Source/Deck.cpp
    Source/DJMixer.h
    Source/DJMixer.cpp
    Source/ThreeBandEQ.h
    Source/ThreeBandEQ.cpp
    Source/DeckPanel.h
    Source/DeckPanel.cpp)
target_compile_definitions(DJMusic PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_USE_MP3AUDIOFORMAT=1)
target_link_libraries(DJMusic PRIVATE
    juce::juce_audio_utils juce::juce_cryptography)
if(MSVC)
    target_compile_options(DJMusic PRIVATE /utf-8)
endif()

# Pruebas del motor: no reproducen sonido en los altavoces.
option(DJMUSIC_BUILD_TESTS "Compilar las pruebas de audio" OFF)
if(DJMUSIC_BUILD_TESTS)
    enable_testing()
    juce_add_console_app(DJMusicTests PRODUCT_NAME "DJMusicTests")
    target_sources(DJMusicTests PRIVATE
        Tests/AudioTests.cpp Source/Deck.cpp Source/DJMixer.cpp Source/ThreeBandEQ.cpp
        Source/MusicAnalysis.cpp Source/PlaybackQueue.cpp Tests/SelectionTests.cpp
        Source/PersonalPlayer.cpp Source/ListeningQueue.cpp Tests/PersonalTests.cpp
        Source/ManagedLibrary.cpp Source/MusicDiscovery.cpp Tests/LibraryTests.cpp)
    target_sources(DJMusicTests PRIVATE Source/SpatialProcessor.cpp Source/AudioRecorder.cpp Tests/SpatialRecordingTests.cpp)
    target_sources(DJMusicTests PRIVATE Tests/PlaylistTests.cpp)
    target_sources(DJMusicTests PRIVATE Source/EffectsProcessor.cpp Tests/EffectsTests.cpp)
    target_sources(DJMusicTests PRIVATE Source/DJTransitions.cpp Tests/TransitionTests.cpp)
    target_include_directories(DJMusicTests PRIVATE Source)
    target_compile_definitions(DJMusicTests PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_USE_MP3AUDIOFORMAT=1)
    target_link_libraries(DJMusicTests PRIVATE
        juce::juce_audio_devices juce::juce_audio_formats juce::juce_cryptography)
    if(MSVC)
        target_compile_options(DJMusicTests PRIVATE /utf-8)
    endif()
    add_test(NAME AudioDJ COMMAND DJMusicTests)
    set_tests_properties(AudioDJ PROPERTIES TIMEOUT 120)
endif()
