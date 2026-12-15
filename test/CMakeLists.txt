add_langulus_test(LangulusRTTITest
   SOURCES     TestConverters.cpp
               TestMetaOf.cpp
               TestRTTI.cpp
               TestRTTIIntent.cpp
               TestRTTIConcepts.cpp
               TestSimilarity.cpp
               TestTag.cpp
               $<$<BOOL:${LANGULUS_OPTION_MANAGED_REFLECTION}>:TestRTTI.cpp>
   LIBRARIES   LangulusRTTI
)

if(LANGULUS_OPTION_MANAGED_REFLECTION AND NOT EMSCRIPTEN)
   add_executable(LangulusRTTIStaticBundleTest TestBundle.cpp)
   target_link_libraries(LangulusRTTIStaticBundleTest PRIVATE LangulusRTTIStatic)
   add_test(NAME LangulusRTTIStaticBundleTest COMMAND LangulusRTTIStaticBundleTest)

   if(LANGULUS_OPTION_SHARED_LIBRARIES)
      add_executable(LangulusRTTISharedBundleTest TestBundle.cpp)
      target_link_libraries(LangulusRTTISharedBundleTest PRIVATE LangulusRTTI)
      add_test(NAME LangulusRTTISharedBundleTest COMMAND LangulusRTTISharedBundleTest)
   endif()

   if(LANGULUS_OPTION_IPO)
      set(ipo_targets LangulusLoggerStatic LangulusRTTIStatic LangulusRTTI LangulusTesting)
      if(TARGET simdutf)
         list(APPEND ipo_targets simdutf)
      endif()
      if(TARGET fmt AND NOT EMSCRIPTEN)
         list(APPEND ipo_targets fmt)
      endif()

      set(ipo_arguments)
      foreach(target IN LISTS ipo_targets)
         foreach(config RELEASE RELWITHDEBINFO)
            list(APPEND ipo_arguments
               "-D${target}_${config}=$<TARGET_PROPERTY:${target},INTERPROCEDURAL_OPTIMIZATION_${config}>")
         endforeach()
      endforeach()
      add_test(NAME LangulusIPOConfigurationTest
         COMMAND ${CMAKE_COMMAND} "-DIPO_TARGETS=${ipo_targets}" ${ipo_arguments}
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/TestIPO.cmake")
   endif()
endif()