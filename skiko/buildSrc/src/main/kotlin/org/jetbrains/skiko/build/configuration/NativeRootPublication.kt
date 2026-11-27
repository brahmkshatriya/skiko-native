package org.jetbrains.skiko.build.configuration

import groovy.json.JsonOutput
import groovy.json.JsonSlurper
import org.gradle.api.Project
import org.gradle.api.publish.tasks.GenerateModuleMetadata
import org.gradle.kotlin.dsl.named

// A JVM target is enabled when producing the native-only KMP root so common metadata is
// compiled with the metadata/JVM compiler. Do not advertise that unpublished forked AWT
// target: non-native consumers continue to use the upstream Skiko coordinates.
fun Project.configureNativeRootPublication() {
    if (!providers.gradleProperty("skiko.native.root.only").map(String::toBoolean).getOrElse(false)) return
    val publishedNativeTargets =
        setOf(
            "linux_x64",
            "linux_arm64",
            "mingw_x64",
            "macos_x64",
            "macos_arm64",
        )
    tasks.named<GenerateModuleMetadata>("generateMetadataFileForKotlinMultiplatformPublication") {
        doLast {
            val metadataFile = outputFile.get().asFile
            @Suppress("UNCHECKED_CAST")
            val metadata = JsonSlurper().parseText(
                metadataFile.readText(Charsets.UTF_8)
            ) as MutableMap<String, Any?>
            @Suppress("UNCHECKED_CAST")
            val variants = metadata["variants"] as List<Map<String, Any?>>
            metadata["variants"] = variants.filter { variant ->
                @Suppress("UNCHECKED_CAST")
                val attributes = variant["attributes"] as? Map<String, Any?>
                val nativeTarget = attributes?.get("org.jetbrains.kotlin.native.target") as? String
                nativeTarget in publishedNativeTargets || variant["name"] in setOf(
                    "metadataApiElements",
                    "metadataSourcesElements",
                )
            }
            metadataFile.writeText(
                JsonOutput.prettyPrint(JsonOutput.toJson(metadata)) + "\n",
                Charsets.UTF_8,
            )
        }
    }
}
