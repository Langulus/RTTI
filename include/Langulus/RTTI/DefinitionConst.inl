///                                                                           
/// Langulus::RTTI                                                            
/// Copyright (c) 2012 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: MIT                                              
///                                                                           
#pragma once
#include "DefinitionConst.hpp"
#include <Langulus/CT/Info.hpp>
#include <Langulus/CT/Versioned.hpp>
#include <Langulus/Assume.hpp>

#if LANGULUS_FEATURE(MANAGED_REFLECTION) and LANGULUS_FEATURE(LOGGING) and not defined(LANGULUS_LOGGER_DISABLE_ERRORS)
   #include <Langulus/Logger.hpp>
#endif

#if not LANGULUS_FEATURE(MANAGED_REFLECTION)
   #include <optional>
#endif

#if 0 or LANGULUS_META_VERBOSITY_MASTER_SWITCH()
   #include <Langulus/Logger.hpp>
   #define VERBOSE(...) Logger::Verbose(__VA_ARGS__)
#else
   #define VERBOSE(...)
#endif


namespace Langulus::RTTI
{
   /// Reflect or return an already reflected constant                        
   ///   @attention when making a shared library and reflecting your enums    
   ///      at library initialization, it is recommended you mark all other   
   ///      relevant instantiations of this function as extern template, to   
   ///      save on a lot of compiler resources:                              
   ///      https://stackoverflow.com/questions/8130602                       
   ///   @tparam E the constant to reflect                                    
   template<class OWNER, class NAMED_VALUE>
   auto DefinitionConst::Reflect() -> DefinitionConst const* {
      std::string token;
      if constexpr (NAMED_VALUE::Token != "")
         token += NAMED_VALUE::Token;
      else {
         token += static_cast<Token>(NameOf<OWNER>());
         token += "::";
         token += LastCppNameOf<NAMED_VALUE::Constant>();
      }

      #if LANGULUS_FEATURE(MANAGED_REFLECTION)
         // Try to get an already existing definition - the const might 
         // have been reflected previously in another shared library    
         const auto cppname = CppNameOf<NAMED_VALUE::Constant>();
         DefinitionConst const* meta = Registry::GetMetaConstByCppName(cppname);
         if (meta /*and meta->IsInRelevantBoundary()*/) {
            if (meta->mNameOfLowercased != Inner::ToLowercase(Inner::NormalizeAtRuntime(token))) {
               #if LANGULUS_FEATURE(LOGGING) and not defined(LANGULUS_LOGGER_DISABLE_ERRORS)
                  Logger::Error("Constant value conflict: `", token, "` and `",
                     meta->mNameOf, "` have the same identity: ", cppname);
               #endif
               throw MetaException {"Constant value conflict", HERE()};
            }
            return meta;
         }

         DefinitionConst& definition = Registry::RegisterConst(cppname, token);
      #else
         // There's no centralized registry when MANAGED_REFLECTION is  
         // disabled, so all we can do is keep a definition on the stack
         // for each translation unit, and rely on hashing and runtime  
         // checks to make sure that definitions are the same           
         static constinit std::optional<DefinitionConst> s_definition;
         if (s_definition.has_value())
            return &s_definition.value();

         const auto cppname = CppNameOf<NAMED_VALUE::Constant>();
         DefinitionConst& definition = s_definition.emplace(cppname);
      #endif

      //                                                                
      // If this is reached, then constant is not defined yet           
      definition.mNameOf = token;
      definition.mNameOf[0] = ToUppercase(definition.mNameOf[0]);

      // Version follows the owning type                                
      definition.mVersionMajor = VersionOf<OWNER>().Major;
      definition.mVersionMinor = VersionOf<OWNER>().Minor;

      // Save the boundary at time of reflection, but don't even        
      // bother if it is the main one                                   
      #if LANGULUS_FEATURE(MANAGED_REFLECTION)
         definition.mBoundaries.insert(LglsBoundary());
      #endif

      // Reflected info                                                 
      definition.mInfoOf = NAMED_VALUE::Info;
      
      // Refer to a heap copy of the data                               
      definition.mType = DefinitionData::Reflect<OWNER>();

      // With this function, you can fill your own memory with an       
      // instance of the constant.                                      
      definition.mFillConstant = [](void* p) {
         new (p) OWNER {NAMED_VALUE::Constant};
      };

      #if LANGULUS_FEATURE(MANAGED_REFLECTION)
         VERBOSE(
            Logger::Yellow, "Constant ", definition.mNameOf,
            " (ID: ", definition.mID, ") ", Logger::Green,
            "registered from ", (Boundary?Boundary:"MAIN")
         );
      #else
         VERBOSE(
            Logger::Yellow, "Constant ", definition.mNameOf,
            Logger::Green, " reflected"
         );
      #endif
      
      return &definition;
   }
}

#undef VERBOSE
