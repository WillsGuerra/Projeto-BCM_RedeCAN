package br.com.bcm_topicosavan

/** BCM1,canValid,speed,internal,ambient,wiper,left,right,hazard,locked,headlight,phase */
data class Telemetry(val canValid: Boolean, val speed: Int, val internal: Int,
    val ambient: Int, val wiper: Int, val left: Boolean, val right: Boolean,
    val hazard: Boolean, val locked: Boolean, val headlight: Int, val phase: Boolean) {
    companion object {
        fun parse(line: String): Telemetry? {
            val fields = line.trim().split(',')
            if (fields.size != 12 || fields[0] != "BCM1") return null
            val n = fields.drop(1).map { it.toIntOrNull() ?: return null }
            if (listOf(n[0],n[5],n[6],n[7],n[8],n[10]).any { it !in 0..1 } ||
                n[1] !in 0..255 || n.subList(2,5).any { it !in 0..100 } || n[9] !in 0..3) return null
            return Telemetry(n[0]==1,n[1],n[2],n[3],n[4],n[5]==1,n[6]==1,n[7]==1,n[8]==1,n[9],n[10]==1)
        }
    }
}

/** Bounded RFCOMM stream parser: handles split and concatenated messages. */
class LineFramer(private val onLine: (String) -> Unit) {
    private val buffer = StringBuilder()
    private var overflow = false
    fun accept(bytes: ByteArray, count: Int) {
        for (i in 0 until count) {
            val c = (bytes[i].toInt() and 255).toChar()
            if (c == '\n') {
                if (!overflow) onLine(buffer.toString())
                buffer.setLength(0); overflow = false
            } else if (!overflow && c != '\r') {
                if (buffer.length < 256) buffer.append(c) else { buffer.setLength(0); overflow = true }
            }
        }
    }
}
