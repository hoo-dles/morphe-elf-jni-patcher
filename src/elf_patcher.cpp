/**
 * Copyright 2026 Hoo-dles
 * https://github.com/hoo-dles/morphe-elf-jni-patcher
 */

#include <jni.h>

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <LIEF/LIEF.hpp>

using namespace std::string_literals;

namespace
{
    constexpr char RELOCATION_ENTRY_CLASS_NAME[] = "hoodles/morphe/patches/shared/misc/pairip/native/RelocationEntry";

    struct RelocationEntry
    {
        uint64_t address;
        std::string symbol;
    };

    // Patch ELF file in-place by adding new dynamic symbols and relocation entries.
    void patch_elf(const std::string &path, const std::vector<RelocationEntry> &patches)
    {
        std::unique_ptr<LIEF::ELF::Binary> elf = LIEF::ELF::Parser::parse(path);
        if (elf == nullptr)
        {
            throw std::runtime_error("LIEF failed to parse ELF at '" + path + "'");
        }

        for (const auto &patch : patches)
        {
            LIEF::ELF::Symbol new_sym;
            new_sym.name(patch.symbol);
            new_sym.type(LIEF::ELF::Symbol::TYPE::FUNC);
            new_sym.binding(LIEF::ELF::Symbol::BINDING::GLOBAL);
            new_sym.visibility(LIEF::ELF::Symbol::VISIBILITY::DEFAULT);

            LIEF::ELF::Symbol &added_sym = elf->add_dynamic_symbol(new_sym);

            LIEF::ELF::Relocation reloc(
                patch.address,
                LIEF::ELF::Relocation::TYPE::AARCH64_JUMP_SLOT,
                LIEF::ELF::Relocation::ENCODING::RELA);
            reloc.symbol(&added_sym);

            elf->add_pltgot_relocation(reloc);
        }

        elf->write(path);
    }

    std::string jstring_to_string(JNIEnv *env, jstring jstr)
    {
        const char *chars = env->GetStringUTFChars(jstr, nullptr);
        std::string result(chars);
        env->ReleaseStringUTFChars(jstr, chars);
        return result;
    }

    void throw_runtime_exception(JNIEnv *env, const std::string &msg)
    {
        jclass exc_class = env->FindClass("java/lang/RuntimeException");
        if (exc_class != nullptr)
        {
            env->ThrowNew(exc_class, msg.c_str());
        }
    }

    // Convert java object to native struct
    RelocationEntry to_relocation_entry(JNIEnv *env, jobject reloc_obj)
    {
        jclass reloc_class = env->FindClass(RELOCATION_ENTRY_CLASS_NAME);
        if (reloc_class == nullptr)
        {
            throw std::runtime_error("could not find class "s + RELOCATION_ENTRY_CLASS_NAME);
        }

        jfieldID address_field = env->GetFieldID(reloc_class, "address", "J");
        jfieldID symbol_field = env->GetFieldID(reloc_class, "symbol", "Ljava/lang/String;");
        if (address_field == nullptr || symbol_field == nullptr)
        {
            throw std::runtime_error("RelocationEntry is missing an expected field");
        }

        jlong address = env->GetLongField(reloc_obj, address_field);
        auto symbol_jstr = static_cast<jstring>(env->GetObjectField(reloc_obj, symbol_field));
        std::string symbol = jstring_to_string(env, symbol_jstr);
        env->DeleteLocalRef(symbol_jstr);
        env->DeleteLocalRef(reloc_class);

        return RelocationEntry{static_cast<uint64_t>(address), symbol};
    }

}

extern "C" JNIEXPORT jboolean JNICALL
Java_hoodles_morphe_patches_shared_misc_pairip_native_ElfPatcher_addRelocations(
    JNIEnv *env,
    jclass,
    jstring j_path,
    jobjectArray j_reloc_entries)
{
    try
    {
        // convert jstring ELF path to string
        std::string path = jstring_to_string(env, j_path);

        // convert jobjectarray to native vector of structs
        jsize len = env->GetArrayLength(j_reloc_entries);
        std::vector<RelocationEntry> entries;
        entries.reserve(static_cast<size_t>(len));
        for (jsize i = 0; i < len; ++i)
        {
            jobject entry_obj = env->GetObjectArrayElement(j_reloc_entries, i);
            entries.push_back(to_relocation_entry(env, entry_obj));
            env->DeleteLocalRef(entry_obj);
        }

        patch_elf(path, entries);
        return JNI_TRUE;
    }
    catch (const std::exception &e)
    {
        throw_runtime_exception(env, e.what());
        return JNI_FALSE;
    }
    catch (...)
    {
        throw_runtime_exception(env, "unknown native error while patching ELF");
        return JNI_FALSE;
    }
}