package org.ivanvhs.ventusample.mobile

import org.junit.Assert.assertThrows
import org.junit.Test
import java.io.File

class NativeRendererBoundsTest {
 @Test fun rejectOutOfRangeMobileRenderBeforeNativeCall(){
  val renderer=NativeRenderer(); assertThrows(IllegalArgumentException::class.java){renderer.render("EastCoast",40,1,1,File("unused.wav"))}; assertThrows(IllegalArgumentException::class.java){renderer.render("EastCoast",90,1,16,File("unused.wav"))}; assertThrows(IllegalArgumentException::class.java){renderer.render("EastCoast",90,-1,1,File("unused.wav"))}
 }
}
