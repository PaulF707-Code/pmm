package io.github.paulf707code.pmm

import android.content.Context

object AudioEngine {
    init {
        System.loadLibrary("pmm_engine")
    }

    private var started = false

    fun start(context: Context): Boolean {
        if (started) return true
        val bytes = context.assets.open("BassE.wav").use { it.readBytes() }
        if (!nativeLoadSample(bytes)) return false
        started = nativeStart()
        return started
    }

    fun stop() {
        if (started) {
            nativeStop()
            started = false
        }
    }

    fun noteOn(note: Int, velocity: Int = 100) {
        if (started) nativeNoteOn(note, velocity)
    }

    private external fun nativeLoadSample(bytes: ByteArray): Boolean
    private external fun nativeStart(): Boolean
    private external fun nativeStop()
    private external fun nativeNoteOn(note: Int, velocity: Int)
}