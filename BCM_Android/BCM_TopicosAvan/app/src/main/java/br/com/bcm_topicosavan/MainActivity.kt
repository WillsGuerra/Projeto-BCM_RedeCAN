package br.com.bcm_topicosavan

import android.Manifest
import android.annotation.SuppressLint
import android.bluetooth.BluetoothAdapter
import android.bluetooth.BluetoothManager
import android.bluetooth.BluetoothSocket
import android.content.Intent
import android.content.pm.PackageManager
import android.graphics.Color
import android.os.Build
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.os.SystemClock
import android.provider.Settings
import android.view.View
import android.widget.*
import androidx.activity.enableEdgeToEdge
import androidx.appcompat.app.AlertDialog
import androidx.appcompat.app.AppCompatActivity
import androidx.core.view.ViewCompat
import androidx.core.view.WindowInsetsCompat
import java.io.IOException
import java.util.Locale
import java.util.UUID

class MainActivity : AppCompatActivity() {
    private val ui = Handler(Looper.getMainLooper())
    private val cyan = Color.rgb(76,214,251)
    private val green = Color.rgb(34,197,94)
    private val muted = Color.rgb(134,147,152)
    private val yellow = Color.rgb(250,204,21)
    private val sppUuid = UUID.fromString("00001101-0000-1000-8000-00805F9B34FB")
    private var session: Session? = null
    private var demo = false
    private var demoTick = 0
    private class Session {
        @Volatile var stopped = false
        private var socket: BluetoothSocket? = null
        @Synchronized fun attach(s: BluetoothSocket): Boolean {
            if (stopped) { runCatching { s.close() }; return false }
            socket = s; return true
        }
        @Synchronized fun stop() { stopped = true; runCatching { socket?.close() }; socket = null }
    }
    private fun tv(id: Int) = findViewById<TextView>(id)
    private fun icon(id: Int, active: Boolean, color: Int) {
        findViewById<ImageView>(id).apply { setColorFilter(if(active) color else muted); alpha=if(active) 1f else .26f }
    }
    private fun status(id: Int, text: String, color: Int) { tv(id).apply { this.text=text; setTextColor(color) } }
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState); window.addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON); enableEdgeToEdge(); setContentView(R.layout.activity_main)
        val root = findViewById<View>(android.R.id.content)
        ViewCompat.setOnApplyWindowInsetsListener(root) { v, insets ->
            val bars=insets.getInsets(WindowInsetsCompat.Type.systemBars() or WindowInsetsCompat.Type.displayCutout())
            v.setPadding(bars.left,bars.top,bars.right,bars.bottom); insets
        }
        findViewById<Button>(R.id.btnConnect).setOnClickListener { chooseDevice() }
        findViewById<Button>(R.id.btnDisconnect).setOnClickListener { disconnect("Desconectado. Toque em Conectar BCM.") }
        findViewById<Button>(R.id.btnDemo).setOnClickListener { if(demo) disconnect("Demo encerrada.") else startDemo() }
        render(null); connection(false,"SPP OFF","ECU OFF","Pareie BCM_ESP32 nas configurações Bluetooth.")
    }
    private fun connection(active: Boolean, bt: String, ecu: String, hint: String) {
        status(R.id.tvBleStatus,bt,if(active) cyan else muted)
        status(R.id.tvEcuStatus,ecu,if(ecu=="ECU ONLINE") green else if(demo) yellow else muted)
        tv(R.id.tvConnectionHint).text=hint
    }
    private fun render(t: Telemetry?) {
        val speed=t?.takeIf { it.canValid }?.speed
        tv(R.id.tvSpeedValue).text=speed?.let { String.format(Locale.ROOT,"%03d",it) }?:"---"
        status(R.id.tvCanStatus,if(speed==null) "CAN --" else "CAN 0x100",if(speed==null) muted else green)
        status(R.id.tvAutoLock,when { speed==null -> "CAN --"; speed>20 && t?.locked==true -> "TRAVADA"; speed>20 -> "ACIMA 20"; else -> "TRAVA >20" },yellow)
        findViewById<DialFace>(R.id.speedFace).update(true,speed)
        findViewById<DialFace>(R.id.bcmFace).update(false,t?.headlight,(t?.wiper?:0)>0,t?.locked==true)
        val head=t?.let { listOf("OFF","LANT","BAIXO","ALTO")[it.headlight] }?:"--"
        tv(R.id.tvRightDialMode).text=head
        status(R.id.tvHeadlightState,head,if(t!=null && t.headlight>0) green else muted)
        icon(R.id.ivHeadlight,t!=null && t.headlight>0,if(t?.headlight==3) cyan else green)
        status(R.id.tvDoorLockState,when(t?.locked){true->"TRAVADA";false->"ABERTA";null->"--"},if(t?.locked==true) green else if(t!=null) yellow else muted)
        icon(R.id.ivDoorLock,t!=null,if(t?.locked==true) green else yellow)
        tv(R.id.tvBuzzerState).text="REMOVIDO"; icon(R.id.ivBuzzerAlarm,false,muted)
        val phase=t?.phase==true
        icon(R.id.ivTurnLeft,phase && (t?.left==true || t?.hazard==true),green)
        icon(R.id.ivTurnRight,phase && (t?.right==true || t?.hazard==true),green)
        icon(R.id.ivHazard,phase && t?.hazard==true,yellow)
        fun level(bar: Int,label: Int,value: Int?) {
            findViewById<ProgressBar>(bar).apply { progress=value?:0; invalidate() }; tv(label).text=value?.let { "$it%" }?:"--%"
        }
        level(R.id.pbInternalLight,R.id.tvInternalLightPct,t?.internal)
        level(R.id.pbAmbientLight,R.id.tvAmbientLightPct,t?.ambient)
        tv(R.id.tvWiperState).text=t?.let { "${it.wiper}%" }?:"--"
    }
    private fun disconnect(message: String) {
        demo=false; ui.removeCallbacks(demoUpdate); session?.stop(); session=null
        render(null); connection(false,"SPP OFF","ECU OFF",message)
    }
    private val demoUpdate=object:Runnable {
        override fun run() { if(!demo) return; val i=demoTick++
            render(Telemetry(true,(i*3)%161,70,65,(i*2)%101,i%30<10,i%30 in 10..19,i%30>=20,i%40>8,(i/8)%4,i%8<4))
            ui.postDelayed(this,125)
        }
    }
    private fun startDemo() { disconnect(""); demo=true; demoTick=0; connection(false,"DEMO","SIMULAÇÃO","Dados simulados — nenhuma conexão com o ESP32."); ui.post(demoUpdate) }
    @SuppressLint("MissingPermission")
    private fun chooseDevice() {
        disconnect("")
        if(Build.VERSION.SDK_INT>=31 && checkSelfPermission(Manifest.permission.BLUETOOTH_CONNECT)!=PackageManager.PERMISSION_GRANTED){
            requestPermissions(arrayOf(Manifest.permission.BLUETOOTH_CONNECT),100); return
        }
        val adapter=getSystemService(BluetoothManager::class.java)?.adapter
        if(adapter==null){ disconnect("Este dispositivo não possui Bluetooth Classic disponível."); return }
        try {
            if(!adapter.isEnabled){ startActivityForResult(Intent(BluetoothAdapter.ACTION_REQUEST_ENABLE),101); return }
            val devices=adapter.bondedDevices.sortedBy { it.name?:it.address }
            if(devices.isEmpty()){ AlertDialog.Builder(this).setMessage("Pareie BCM_ESP32 primeiro nas configurações Bluetooth.")
                .setPositiveButton("Configurações"){_,_->startActivity(Intent(Settings.ACTION_BLUETOOTH_SETTINGS))}.setNegativeButton("Cancelar",null).show(); return }
            AlertDialog.Builder(this).setTitle("Dispositivos pareados")
                .setItems(devices.map { "${it.name?:"Sem nome"}  ${it.address}" }.toTypedArray()){_,i->connect(devices[i])}
                .setNeutralButton("Parear outro"){_,_->startActivity(Intent(Settings.ACTION_BLUETOOTH_SETTINGS))}.setNegativeButton("Cancelar",null).show()
        }catch(e:Exception){disconnect("Bluetooth: ${e.message?:"erro de acesso"}")}
    }
    override fun onRequestPermissionsResult(requestCode:Int,permissions:Array<out String>,grantResults:IntArray){
        super.onRequestPermissionsResult(requestCode,permissions,grantResults)
        if(requestCode==100){if(grantResults.firstOrNull()==PackageManager.PERMISSION_GRANTED) chooseDevice() else disconnect("Permita Dispositivos próximos para conectar.")}
    }
    @Deprecated("Legacy activity result for API 24 compatibility")
    override fun onActivityResult(requestCode:Int,resultCode:Int,data:Intent?){super.onActivityResult(requestCode,resultCode,data);if(requestCode==101){if(resultCode==RESULT_OK) chooseDevice() else disconnect("Bluetooth não ativado.")}}
    @SuppressLint("MissingPermission")
    private fun connect(device: android.bluetooth.BluetoothDevice){
        disconnect(""); val s=Session();session=s
        connection(false,"CONECTANDO","ECU --","Estabelecendo conexão SPP…")
        val timeout=Runnable{if(session===s) disconnect("Tempo limite da conexão. Confira o pareamento e o ESP32.")}
        ui.postDelayed(timeout,15000)
        Thread {
            try {
                // Firmware usa ESP_SPP_SEC_NONE: socket RFCOMM sem autenticação do enlace, apenas bancada.
                val socket=device.createInsecureRfcommSocketToServiceRecord(sppUuid)
                if(!s.attach(socket)) return@Thread
                socket.connect(); if(s.stopped) return@Thread
                ui.post{if(session===s){ui.removeCallbacks(timeout);connection(true,"SPP OK","ECU --","Conectado; aguardando telemetria BCM1…")}}
                val input=socket.inputStream; val output=socket.outputStream; val buf=ByteArray(512)
                var last=SystemClock.elapsedRealtime(); var lastPoll=0L; var stale=false
                val framer=LineFramer { line -> Telemetry.parse(line)?.let { t ->
                    last=SystemClock.elapsedRealtime();stale=false
                    ui.post{if(session===s){render(t);connection(true,"SPP OK","ECU ONLINE","Telemetria BCM — atualização automática")}}
                }}
                while(!s.stopped){
                    val now=SystemClock.elapsedRealtime()
                    if(now-lastPoll>=125){output.write('?'.code);output.flush();lastPoll=now}
                    if(input.available()>0){val n=input.read(buf);if(n<0) throw IOException("Conexão encerrada");framer.accept(buf,n)}
                    if(now-last>1800 && !stale){stale=true;ui.post{if(session===s){render(null);connection(true,"SPP OK","SEM DADOS","Sem telemetria. Confira se gravou o firmware BCM1.")}}}
                    if(now-last>12000) throw IOException("Sem telemetria BCM1; atualize o firmware e reconecte.")
                    Thread.sleep(25)
                }
            }catch(e:Exception){ui.post{if(session===s) disconnect(e.message?:"Conexão interrompida.")}}
            finally{s.stop();ui.post{if(session===s) ui.removeCallbacks(timeout)}}
        }.start()
    }
    override fun onStop(){super.onStop();disconnect("Monitor em segundo plano. Reconecte ao retornar.")}
    override fun onDestroy(){session?.stop();ui.removeCallbacksAndMessages(null);super.onDestroy()}
}
