package org.jetbrains.skiko

import org.jetbrains.skia.Bitmap
import org.jetbrains.skia.Canvas
import org.jetbrains.skia.Color
import org.jetbrains.skia.ColorAlphaType
import org.jetbrains.skia.ColorSpace
import org.jetbrains.skia.ImageInfo
import org.jetbrains.skia.PixelGeometry
import org.jetbrains.skia.Pixmap
import org.jetbrains.skia.Surface
import org.jetbrains.skia.SurfaceProps
import org.jetbrains.skia.gpu.ganesh.flush

internal class WindowsSoftwareRenderer(
    private val window: WindowsNativeWindow,
    override val renderApi: GraphicsApi,
    private val pixelGeometry: PixelGeometry,
) : WindowsLayerRenderer {
    init {
        require(renderApi == GraphicsApi.SOFTWARE_FAST || renderApi == GraphicsApi.SOFTWARE_COMPAT)
    }

    override val description: String =
        when (renderApi) {
            GraphicsApi.SOFTWARE_FAST -> "Skia Raster/Win32 GDI"
            else -> "Skia Raster/Win32 GDI (compatibility)"
        }

    override val deviceName: String = "Software"
    override val effectiveFrameBufferCount: Int = 1

    private var bitmap: Bitmap? = null
    private var pixmap: Pixmap? = null
    private var surface: Surface? = null
    private var width = 0
    private var height = 0
    private var hasValidContents = false
    private var closed = false

    override fun render(
        width: Int,
        height: Int,
        waitForVsync: Boolean,
        block: (Canvas) -> Unit,
    ) {
        renderFrame(
            width = width,
            height = height,
            waitForVsync = waitForVsync,
            preserveBackBuffer = false,
        ) { canvas, _ ->
            block(canvas)
            null
        }
    }

    override fun renderFrame(
        width: Int,
        height: Int,
        waitForVsync: Boolean,
        preserveBackBuffer: Boolean,
        draw: (canvas: Canvas, bufferAge: Int) -> IntArray?,
    ) {
        check(!closed) { "Renderer is closed" }
        val recreated = ensureSurface(width, height)
        val rasterSurface = checkNotNull(surface)
        val bufferAge = if (preserveBackBuffer && !recreated && hasValidContents) 1 else 0
        if (!preserveBackBuffer) {
            rasterSurface.canvas.clear(Color.TRANSPARENT)
        }
        draw(rasterSurface.canvas, bufferAge)
        hasValidContents = true
        rasterSurface.flush()
        val pixels = checkNotNull(pixmap)
        window.presentSoftwareFrame(pixels.addr, width, height, pixels.rowBytes)
    }

    override fun snapshot(width: Int, height: Int): Bitmap {
        check(!closed) { "Renderer is closed" }
        ensureSurface(width, height)
        val result = Bitmap()
        check(result.allocPixels(imageInfo(width, height))) {
            "Could not allocate a Skia screenshot bitmap"
        }
        if (!checkNotNull(surface).readPixels(result, 0, 0)) {
            result.close()
            error("Could not read pixels from the Skia raster surface")
        }
        return result
    }

    private fun ensureSurface(newWidth: Int, newHeight: Int): Boolean {
        require(newWidth > 0 && newHeight > 0)
        if (surface != null && width == newWidth && height == newHeight) return false

        closeSurface()
        width = newWidth
        height = newHeight
        bitmap =
            Bitmap().also {
                check(it.allocPixels(imageInfo(width, height))) {
                    "Could not allocate a Skia software framebuffer"
                }
            }
        pixmap = checkNotNull(bitmap?.peekPixels())
        surface =
            Surface.makeRasterDirect(
                pixmap = checkNotNull(pixmap),
                surfaceProps = SurfaceProps(pixelGeometry = pixelGeometry),
            )
        return true
    }

    override fun trimMemory() {
        if (closed) return
        closeSurface()
        width = 0
        height = 0
    }

    override fun close(contextLost: Boolean) {
        if (closed) return
        closed = true
        closeSurface()
    }

    private fun closeSurface() {
        hasValidContents = false
        surface?.close()
        surface = null
        pixmap?.close()
        pixmap = null
        bitmap?.close()
        bitmap = null
    }

    private fun imageInfo(width: Int, height: Int): ImageInfo =
        ImageInfo.makeN32(width, height, ColorAlphaType.PREMUL, ColorSpace.sRGB)
}
