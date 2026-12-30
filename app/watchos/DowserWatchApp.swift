// Dowser on the wrist: the same game as the iPhone, seen a little closer.
// Hold a side of the screen to walk, flick up to jump, tap to talk or swing.
import SwiftUI
import CoreGraphics

@main
struct DowserWatchApp: App {
    var body: some Scene { WindowGroup { GameView() } }
}

@MainActor
final class Wrist: ObservableObject {
    @Published private(set) var picture: CGImage?
    private var pixels: UnsafeMutablePointer<UInt32>?
    private var width = 0, height = 0
    private let start = Date()

    // the finger that is down
    private var since: Date?
    private var x: CGFloat = 0, base: CGFloat = 0
    private var moved = false
    private var walking: Int32?
    private var topped: UInt32 = 0

    private static let left: Int32 = 97, right: Int32 = 100, jump: Int32 = 119   // a, d, w
    private static let hold: TimeInterval = 0.18

    private var tick: UInt32 { UInt32(Date().timeIntervalSince(start) * 100) }

    /// One picture pixel to one point, which is two on the screen.
    func fit(_ size: CGSize) {
        let w = Int(size.width), h = Int(size.height)
        guard w > 1, h > 1, w != width || h != height else { return }
        width = w
        height = h
        if pixels == nil {
            pixels = mirage_start(Int32(w), Int32(h))
            mirage_wrist()
        } else {
            mirage_resize(Int32(w), Int32(h))
        }
        render()
    }

    func step() {
        guard pixels != nil else { return }
        if let since, walking == nil, Date().timeIntervalSince(since) > Self.hold { walk() }
        if let walking, tick &- topped >= 5 {   // the game walks for as long as the key keeps arriving
            topped = tick
            mirage_key(walking, tick)
        }
        if mirage_tick(tick) != 0 { render() }
    }

    private func walk() {
        walking = x < CGFloat(width) / 2 ? Self.left : Self.right
    }

    func finger(at point: CGPoint, from origin: CGPoint) {
        if since == nil {
            since = Date()
            base = origin.y
            moved = false
        }
        x = point.x
        if abs(point.x - origin.x) > 12 || abs(point.y - origin.y) > 12 { moved = true }
        if base - point.y > 18 {   // a flick up, which leaves a walk going
            mirage_key(Self.jump, tick)
            base = point.y
        } else {
            base = max(base, point.y)
        }
        if walking != nil || abs(point.x - origin.x) > 12 { walk() }
    }

    func lift() {
        if let since, !moved, Date().timeIntervalSince(since) < Self.hold {
            tap()
        }
        rest()
    }

    func tap() {
        mirage_tap(tick)
        render()
    }

    /// The finger is gone, or the wrist is down.
    func rest() {
        since = nil
        guard walking != nil else { return }
        walking = nil
        mirage_release()
    }

    /// 0x00RRGGBB in memory is little-endian xRGB, which Core Graphics reads directly.
    private func render() {
        guard let pixels else { return }
        let data = Data(bytes: pixels, count: width * height * 4) as CFData
        guard let provider = CGDataProvider(data: data) else { return }
        picture = CGImage(width: width, height: height, bitsPerComponent: 8, bitsPerPixel: 32, bytesPerRow: width * 4,
                          space: CGColorSpaceCreateDeviceRGB(),
                          bitmapInfo: CGBitmapInfo(rawValue: CGBitmapInfo.byteOrder32Little.rawValue | CGImageAlphaInfo.noneSkipFirst.rawValue),
                          provider: provider, decode: nil, shouldInterpolate: false, intent: .defaultIntent)
    }
}

struct GameView: View {
    @StateObject private var game = Wrist()
    @Environment(\.scenePhase) private var phase
    private let clock = Timer.publish(every: 1.0 / 30, on: .main, in: .common).autoconnect()

    var body: some View {
        GeometryReader { space in
            ZStack {
                Color.black
                if let picture = game.picture {
                    Image(decorative: picture, scale: 1).resizable().interpolation(.none)
                }
            }
            .frame(width: space.size.width, height: space.size.height)
            .contentShape(Rectangle())
            .gesture(DragGesture(minimumDistance: 0)
                .onChanged { game.finger(at: $0.location, from: $0.startLocation) }
                .onEnded { _ in game.lift() })
            .onAppear { game.fit(space.size) }
            .onChange(of: space.size) { _, size in game.fit(size) }
        }
        // the clock keeps the top strip, so the hearts are never under it or the corners
        .ignoresSafeArea(edges: [.horizontal, .bottom])
        .onReceive(clock) { _ in if phase == .active { game.step() } }
        .onChange(of: phase) { _, now in if now != .active { game.rest() } }
        .accessibilityElement()
        .accessibilityLabel("Dowser")
        .accessibilityHint("Hold a side to walk, flick up to jump, tap to talk or swing")
        .accessibilityAction { game.tap() }
    }
}
