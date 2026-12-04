package br.com.bcm_topicosavan

import org.junit.Assert.*
import org.junit.Test

class TelemetryTest {
    private val line = "BCM1,1,38,70,65,45,1,0,0,1,2,1"
    @Test fun validFrame() {
        val t=Telemetry.parse(line)!!
        assertTrue(t.canValid && t.left && t.locked && t.phase)
        assertEquals(38,t.speed);assertEquals(70,t.internal);assertEquals(65,t.ambient)
        assertEquals(45,t.wiper);assertEquals(2,t.headlight);assertFalse(t.right)
    }
    @Test fun invalidFrame() {
        assertNull(Telemetry.parse("ESP32 recebeu: ?"))
        assertNull(Telemetry.parse(line.replace(",38,",",256,")))
        assertNull(Telemetry.parse(line.replace(",70,",",101,")))
        assertFalse(Telemetry.parse(line.replaceFirst("BCM1,1","BCM1,0"))!!.canValid)
    }
    @Test fun streamFragmentation() {
        val frames=mutableListOf<Telemetry>()
        val framer=LineFramer { Telemetry.parse(it)?.let(frames::add) }
        ("hello\r\n"+line+"\r\n"+line+"\n").toByteArray().forEach{framer.accept(byteArrayOf(it),1)}
        assertEquals(2,frames.size)
        val data=("X".repeat(300)+"\n"+line+"\n").toByteArray();framer.accept(data,data.size)
        assertEquals(3,frames.size)
    }
}
