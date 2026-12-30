package org.jetbrains.skiko

import org.jetbrains.skia.Canvas

internal interface MacosNativeRenderer {
    val description: String

    fun render(
        width: Int,
        height: Int,
        waitForVsync: Boolean,
        block: (Canvas) -> Unit,
    ): Boolean

    fun renderFrame(
        width: Int,
        height: Int,
        waitForVsync: Boolean,
        preserveBackBuffer: Boolean,
        draw: (canvas: Canvas, bufferAge: Int) -> IntArray?,
    ): Boolean = render(width, height, waitForVsync) { canvas -> draw(canvas, 0) }

    fun trimMemory() {}

    fun close()
}
