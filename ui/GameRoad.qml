import QtQuick
import AutoConfigUi

Canvas {
    id: road
    required property var game
    readonly property real leftEdge: width * .125
    readonly property real roadWidth: width * .75
    readonly property var trafficPaint: ["#e3ddd7", "#557a8b", "#917460", "#9f5a50", "#637568"]
    renderTarget: Canvas.Image

    Connections {
        target: road.game
        function onFrameChanged() { if (road.visible) road.requestPaint() }
        function onVehicleChanged() { road.requestPaint() }
    }
    onVisibleChanged: if (visible) requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()

    function car(ctx, x, y, size, paint, model, player) {
        ctx.save()
        ctx.translate(x, y)
        ctx.scale(size, size)
        const nose = model === "corvette" ? 13 : 17
        const cabin = model === "mustang" ? -6 : -15
        ctx.fillStyle = "#080a0c"
        ctx.beginPath()
        ctx.ellipse(-22, -42, 44, 89)
        ctx.fill()

        for (const side of [-1, 1]) {
            ctx.fillStyle = "#101113"
            ctx.fillRect(side * 16 - 4, -29, 8, 17)
            ctx.fillRect(side * 16 - 4, 16, 8, 17)
            ctx.fillStyle = player && road.game.vehicle.wheels ? "#cfad86" : "#525357"
            ctx.fillRect(side * 18 - 1, -26, 2, 10)
            ctx.fillRect(side * 18 - 1, 19, 2, 10)
        }

        const finish = ctx.createLinearGradient(-20, 0, 20, 0)
        finish.addColorStop(0, Qt.darker(paint, 1.85))
        finish.addColorStop(.22, paint)
        finish.addColorStop(.57, Qt.lighter(paint, 1.22))
        finish.addColorStop(1, Qt.darker(paint, 1.9))
        ctx.beginPath()
        ctx.moveTo(-nose, -39)
        ctx.quadraticCurveTo(0, -46, nose, -39)
        ctx.lineTo(18, -26)
        ctx.lineTo(16, 14)
        ctx.lineTo(19, 31)
        ctx.quadraticCurveTo(16, 41, 0, 41)
        ctx.quadraticCurveTo(-16, 41, -19, 31)
        ctx.lineTo(-16, 14)
        ctx.lineTo(-18, -26)
        ctx.closePath()
        ctx.fillStyle = finish
        ctx.fill()
        ctx.lineWidth = 1.2
        ctx.strokeStyle = player ? "#e6c7a5" : "#a8a8a1"
        ctx.stroke()

        ctx.fillStyle = "#1b282e"
        ctx.beginPath()
        ctx.moveTo(-12, cabin)
        ctx.quadraticCurveTo(0, cabin - 5, 12, cabin)
        ctx.lineTo(13, 19)
        ctx.quadraticCurveTo(0, 25, -13, 19)
        ctx.closePath()
        ctx.fill()
        ctx.fillStyle = "#566975"
        ctx.beginPath()
        ctx.moveTo(-11, cabin + 1)
        ctx.quadraticCurveTo(0, cabin - 2, 11, cabin + 1)
        ctx.lineTo(9, cabin + 10)
        ctx.lineTo(-9, cabin + 10)
        ctx.closePath()
        ctx.fill()
        ctx.fillStyle = Qt.lighter(paint, 1.08)
        ctx.fillRect(-8, cabin + 11, 16, 13)
        ctx.fillStyle = "#eee3c8"
        ctx.fillRect(-14, -36, 8, 3)
        ctx.fillRect(6, -36, 8, 3)
        ctx.fillStyle = "#e56555"
        ctx.fillRect(-14, 32, 8, 3)
        ctx.fillRect(6, 32, 8, 3)
        ctx.fillStyle = "#171a1e"
        ctx.fillRect(-7, -38, 14, 2)
        ctx.fillRect(-5, 36, 10, 2)
        ctx.restore()
    }

    onPaint: {
        const ctx = getContext("2d")
        const left = leftEdge
        const w = roadWidth
        const right = left + w
        const offset = game.roadOffset
        const scale = Math.min(w / 230, height / 415, 1.5)
        ctx.clearRect(0, 0, width, height)
        ctx.fillStyle = "#1c2526"
        ctx.fillRect(0, 0, width, height)

        const asphalt = ctx.createLinearGradient(left, 0, right, 0)
        asphalt.addColorStop(0, "#272d31")
        asphalt.addColorStop(.48, "#34393d")
        asphalt.addColorStop(1, "#252a2e")
        ctx.fillStyle = asphalt
        ctx.fillRect(left, 0, w, height)
        ctx.fillStyle = "rgba(233,231,206,.09)"
        for (let i = 0; i < 130; ++i) {
            const y = (i * 47 % Math.max(1, height) + offset) % Math.max(1, height)
            ctx.fillRect(left + (i * 83 % Math.max(1, w)), y, 1.8, 1)
        }

        ctx.fillStyle = "#c2976d"
        ctx.fillRect(left - 3, 0, 3, height)
        ctx.fillRect(right, 0, 3, height)
        ctx.fillStyle = "#c5c3b9"
        ctx.fillRect(left + 7, 0, 1.5, height)
        ctx.fillRect(right - 8, 0, 1.5, height)

        for (let y = offset - 64; y < height + 30; y += 64) {
            ctx.fillStyle = "#abada5"
            for (let lane = 1; lane < 4; ++lane)
                ctx.fillRect(left + w * lane / 4 - 1, y, 2, 25)
            ctx.fillStyle = "#bb906b"
            ctx.fillRect(left - 13, y + 11, 4, 15)
            ctx.fillRect(right + 9, y + 11, 4, 15)
        }

        for (const obj of game.traffic) {
            const x = left + w * obj.x
            const y = height * obj.y
            if (obj.obstacle) {
                ctx.fillStyle = "#171719"
                ctx.fillRect(x - 19 * scale, y - 11 * scale, 38 * scale, 22 * scale)
                for (let i = -1; i <= 1; ++i) {
                    ctx.fillStyle = i === 0 ? "#ffe6b9" : "#da8b4f"
                    ctx.fillRect(x + i * 12 * scale - 4 * scale, y - 8 * scale, 8 * scale, 16 * scale)
                }
            } else {
                car(ctx, x, y, scale * .83, trafficPaint[obj.paint], "traffic", false)
            }
        }

        car(ctx, left + w * game.playerX, height * .81, scale, game.vehicle.color || "#aa7858",
            game.vehicle.id || "corvette", true)
        if (game.impact > .72) {
            ctx.fillStyle = "rgba(205,82,65,.19)"
            ctx.fillRect(0, 0, width, height)
        }
    }
}
